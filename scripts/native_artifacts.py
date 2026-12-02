#!/usr/bin/env python3
"""Validate and assemble the native artifacts produced by one CI run."""

import argparse
import hashlib
import json
import platform as host_platform
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[1]
LIBRARIES = {
    "linux-x86_64": "META-INF/native/linux64/libzksnarkjni.so",
    "linux-arm64": "META-INF/native/linux64/aarch64/libzksnarkjni.so",
    "macos-x86_64": "META-INF/native/osx64/libzksnarkjni.jnilib",
    "macos-arm64": "META-INF/native/osx64/aarch64/libzksnarkjni.jnilib",
}
GLIBC_BASELINES = {"linux-x86_64": (2, 17), "linux-arm64": (2, 17)}
MACOS_BASELINES = {"macos-x86_64": (10, 13, 0), "macos-arm64": (11, 0, 0)}
RELEASE_SUITES = {"LibrustzcashTest", "LibsodiumTest"}
SPECIALIZED_LIBRARIES = {
    "NativeInitializationTest": "init.test.library",
    "NativePanicBoundaryTest": "panic.test.library",
    "NativeProvingResourcesTest": "resources.test.library",
}


def command(*args, cwd=ROOT):
    return subprocess.check_output(args, cwd=cwd, text=True).strip()


def digest(data):
    return hashlib.sha256(data).hexdigest()


def binary_platform(data):
    if len(data) >= 20 and data[:6] == b"\x7fELF\x02\x01":
        machine = struct.unpack_from("<H", data, 18)[0]
        return {62: "linux-x86_64", 183: "linux-arm64"}.get(machine)
    if len(data) >= 8 and data[:4] == b"\xcf\xfa\xed\xfe":
        cpu = struct.unpack_from("<I", data, 4)[0]
        return {0x01000007: "macos-x86_64", 0x0100000C: "macos-arm64"}.get(cpu)
    return None


def macos_minimum_version(platform, source):
    output = command("xcrun", "vtool", "-show-build", str(source))
    commands = re.findall(r"^\s*cmd (\S+)$", output, re.MULTILINE)
    if commands == ["LC_VERSION_MIN_MACOSX"]:
        field = "version"
    elif commands == ["LC_BUILD_VERSION"] and re.search(
            r"^\s*platform MACOS$", output, re.MULTILINE):
        field = "minos"
    else:
        raise ValueError(f"Missing macOS deployment target in {source}")
    versions = re.findall(rf"^\s*{field} (\d+(?:\.\d+){{0,2}})$", output, re.MULTILINE)
    if len(versions) != 1:
        raise ValueError(f"Expected one macOS deployment target in {source}")
    version = tuple(map(int, versions[0].split(".")))
    baseline = MACOS_BASELINES[platform]
    if version > baseline:
        limit = ".".join(map(str, baseline))
        raise ValueError(f"{platform} requires macOS {versions[0]}, exceeding baseline {limit}")
    return versions[0]


def glibc_requirement(platform, source):
    output = command("readelf", "--version-info", "--wide", str(source))
    versions = re.findall(r"\bName: GLIBC_(\S+)", output)
    if not versions or any(not re.fullmatch(r"\d+(?:\.\d+)+", v) for v in versions):
        raise ValueError(f"Unknown glibc requirement for {platform}: {versions}")
    required = max(tuple(map(int, v.split("."))) for v in versions)
    version = ".".join(map(str, required))
    baseline = GLIBC_BASELINES[platform]
    if required > baseline:
        limit = ".".join(map(str, baseline))
        raise ValueError(f"{platform} requires glibc {version}, exceeding baseline {limit}")
    return version


def check_jar_glibc(jar_path):
    with ZipFile(jar_path) as jar, tempfile.TemporaryDirectory() as directory:
        for platform in GLIBC_BASELINES:
            source = jar.extract(LIBRARIES[platform], directory)
            print(f"{platform} requires glibc {glibc_requirement(platform, source)}")


def test_results(directory, required_suites=RELEASE_SUITES):
    required = set(required_suites)
    results = {}
    for path in Path(directory).glob("TEST-*.xml"):
        suite = ET.parse(path).getroot()
        package, _, name = suite.attrib["name"].rpartition(".")
        if package != "org.tron.common.zksnark":
            name = suite.attrib["name"]
        properties = {p.get("name") for p in suite.findall("properties/property")}
        required.update(s for s, prop in SPECIALIZED_LIBRARIES.items() if prop in properties)
        counts = {key: int(suite.get(key, "0")) for key in ("tests", "failures", "errors", "skipped")}
        if counts["failures"] or counts["errors"] or counts["tests"] <= 0:
            raise ValueError(f"Tests did not all pass: {name}: {counts}")
        if counts["skipped"]:
            if name in SPECIALIZED_LIBRARIES and counts["skipped"] == counts["tests"]:
                continue  # A suite skipped in full cannot satisfy a required suite below.
            raise ValueError(f"Unexpected skipped tests: {name}: {counts}")
        results[name] = counts["tests"]
    missing = required.difference(results)
    if missing:
        raise ValueError(f"Required JNI test suites did not run: {sorted(missing)}")
    return results


def record(platform, build_root):
    relative = LIBRARIES[platform]
    source = build_root / "resources" / relative
    data = source.read_bytes()
    if binary_platform(data) != platform:
        raise ValueError(f"Wrong architecture for {source}")
    if platform in MACOS_BASELINES:
        compatibility = {"macos_minimum_version": macos_minimum_version(platform, source)}
    else:
        compatibility = {"glibc_required_version": glibc_requirement(platform, source)}
    nm_args = ("nm", "-D", "--defined-only") if platform.startswith("linux") else ("nm", "-gU")
    symbols = {line.split()[-1].lstrip("_") for line in command(*nm_args, str(source)).splitlines() if line.split()}
    expected = set()
    for header in (build_root / "include").glob("org_tron_common_zksnark_*.h"):
        expected.update(re.findall(r"JNICALL\s+(Java_\w+)", header.read_text()))
    if not expected or not expected.issubset(symbols):
        raise ValueError(f"Missing JNI exports: {sorted(expected - symbols)}")
    rust_repo = ROOT / "rust/librustzcash"
    dirty = subprocess.call(["git", "diff", "--quiet", "HEAD", "--ignore-submodules=none"], cwd=ROOT) != 0
    metadata = {
        "schema": 1,
        "platform": platform,
        "sdk_commit": command("git", "rev-parse", "HEAD"),
        "rust_commit": command("git", "rev-parse", "HEAD", cwd=rust_repo),
        "source_dirty": dirty,
        "path": relative,
        "sha256": digest(data),
        "rustc": command("rustc", "--version"),
        "cmake": command("cmake", "--version").splitlines()[0],
        "build_host": host_platform.platform(),
        "java_runtime": subprocess.run(["java", "-version"], check=True,
                                       capture_output=True, text=True).stderr.strip(),
        "libsodium_version": "1.0.15",
        "libsodium_archive_sha256": "fb6a9e879a2f674592e4328c5d9f79f082405ee4bb05cb6e679b90afe9e178f4",
        "java_tests": test_results(ROOT / "target/surefire-reports"),
        "jni_exports": sorted(expected),
    }
    metadata.update(compatibility)
    artifact = build_root / "artifact"
    if artifact.exists():
        shutil.rmtree(artifact)
    destination = artifact / "resources" / relative
    destination.parent.mkdir(parents=True)
    shutil.copy2(source, destination)
    (artifact / "manifest.json").write_text(json.dumps(metadata, indent=2) + "\n")
    print(json.dumps(metadata, indent=2))


def validate_artifacts(directory, sdk_commit, rust_commit):
    validated = {}
    for path in sorted(directory.glob("*/manifest.json")):
        metadata = json.loads(path.read_text())
        platform = metadata.get("platform")
        if platform not in LIBRARIES or platform in validated:
            raise ValueError(f"Unexpected or duplicate platform: {platform}")
        if metadata.get("schema") != 1 or metadata.get("source_dirty") is not False:
            raise ValueError(f"Invalid manifest or uncommitted source: {platform}")
        if metadata.get("sdk_commit") != sdk_commit or metadata.get("rust_commit") != rust_commit:
            raise ValueError(f"Mixed source revisions: {platform}")
        if metadata.get("path") != LIBRARIES[platform]:
            raise ValueError(f"Unexpected library path: {platform}")
        source = path.parent / "resources" / LIBRARIES[platform]
        data = source.read_bytes()
        if source.is_symlink() or digest(data) != metadata.get("sha256") or binary_platform(data) != platform:
            raise ValueError(f"Library checksum or architecture mismatch: {platform}")
        tests = metadata.get("java_tests", {})
        if not RELEASE_SUITES.issubset(tests) or not all(isinstance(n, int) and n > 0 for n in tests.values()):
            raise ValueError(f"Missing successful JNI tests: {platform}")
        validated[platform] = (metadata, source)
    if set(validated) != set(LIBRARIES):
        raise ValueError(f"Missing platforms: {sorted(set(LIBRARIES) - set(validated))}")
    dependency_versions = {(m["rustc"], m["libsodium_version"], m["libsodium_archive_sha256"]) for m, _ in validated.values()}
    if len(dependency_versions) != 1:
        raise ValueError("Mixed Rust or libsodium versions")
    return validated


def assemble(directory, destination):
    sdk_commit = command("git", "rev-parse", "HEAD")
    rust_commit = command("git", "rev-parse", "HEAD:rust/librustzcash")
    artifacts = validate_artifacts(directory, sdk_commit, rust_commit)
    # Validation finishes before writing anything into the packaging directory.
    resources = destination / "resources"
    if resources.exists():
        shutil.rmtree(resources)
    for metadata, source in artifacts.values():
        output = resources / metadata["path"]
        output.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, output)
    (destination / "native-manifest.json").write_text(json.dumps(
        [metadata for metadata, _ in artifacts.values()], indent=2) + "\n")
    print(f"Validated and assembled {len(artifacts)} platforms")


def verify_jar(directory, jar_path):
    manifests = json.loads((directory / "native-manifest.json").read_text())
    if not isinstance(manifests, list) or not all(isinstance(m, dict) for m in manifests):
        raise ValueError("Invalid native manifest")
    entries = [(m.get("platform"), m.get("path")) for m in manifests]
    if len(entries) != len(LIBRARIES) or any(entries.count(pair) != 1 for pair in LIBRARIES.items()):
        raise ValueError("Manifest must contain each expected platform and library path exactly once")
    with ZipFile(jar_path) as jar:
        libraries = [n for n in jar.namelist() if n.startswith("META-INF/native/") and not n.endswith("/")]
        if sorted(libraries) != sorted(LIBRARIES.values()):
            raise ValueError("Packaged JAR does not contain exactly the four expected libraries")
        for metadata in manifests:
            if digest(jar.read(metadata["path"])) != metadata["sha256"]:
                raise ValueError(f"Packaged JAR checksum mismatch: {metadata['platform']}")
    print(f"Verified all four native libraries in {jar_path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    rec = commands.add_parser("record")
    rec.add_argument("platform", choices=LIBRARIES)
    rec.add_argument("build_root", type=Path)
    check = commands.add_parser("check-tests", help="Check a dedicated JNI job's Surefire reports")
    check.add_argument("directory", type=Path)
    check.add_argument("--require", nargs="+", choices=sorted(SPECIALIZED_LIBRARIES), required=True)
    glibc = commands.add_parser("check-jar-glibc", help="Check both packaged Linux libraries with readelf")
    glibc.add_argument("jar", type=Path)
    for name in ("assemble", "verify-jar"):
        sub = commands.add_parser(name)
        sub.add_argument("source", type=Path)
        sub.add_argument("destination", type=Path)
    args = parser.parse_args()
    if args.command == "record":
        record(args.platform, args.build_root)
    elif args.command == "check-tests":
        test_results(args.directory, args.require)
    elif args.command == "check-jar-glibc":
        check_jar_glibc(args.jar)
    elif args.command == "assemble":
        assemble(args.source, args.destination)
    else:
        verify_jar(args.source, args.destination)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, KeyError) as error:
        sys.exit(str(error))
