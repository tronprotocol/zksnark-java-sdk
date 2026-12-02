import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import native_artifacts as artifacts


class SurefireValidationTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for name in artifacts.RELEASE_SUITES:
            self.report(name)

    def report(self, name, *, properties=(), **counts):
        attrs = dict(tests=1, skipped=0, failures=0, errors=0)
        attrs.update(counts)
        suite = ET.Element("testsuite", name="org.tron.common.zksnark." + name,
                           **{key: str(value) for key, value in attrs.items()})
        props = ET.SubElement(suite, "properties")
        for prop in properties:
            ET.SubElement(props, "property", name=prop, value="/test/library")
        path = self.root / f"TEST-{name}.xml"
        ET.ElementTree(suite).write(path)
        return path

    def test_release_manifest_counts_only_executed_suites(self):
        for name in artifacts.SPECIALIZED_LIBRARIES:
            self.report(name, skipped=1)
        self.assertEqual(artifacts.test_results(self.root), dict.fromkeys(artifacts.RELEASE_SUITES, 1))
        self.report("NativeInitializationTest", tests=2)
        self.assertEqual(artifacts.test_results(self.root)["NativeInitializationTest"], 2)

    def test_release_rejects_missing_empty_or_skipped_required_suite(self):
        path = self.report("LibsodiumTest", skipped=1)
        with self.assertRaises(ValueError):
            artifacts.test_results(self.root)
        self.report("LibsodiumTest", tests=0)
        with self.assertRaises(ValueError):
            artifacts.test_results(self.root)
        path.unlink()
        with self.assertRaisesRegex(ValueError, "LibsodiumTest"):
            artifacts.test_results(self.root)

    def test_unexpected_skips_and_specialized_failures_still_block(self):
        for name, counts in [
            ("OtherTest", {"skipped": 1}),
            ("NativeInitializationTest", {"tests": 2, "skipped": 1}),
            ("NativeInitializationTest", {"tests": 2, "skipped": 1, "failures": 1}),
            ("NativeInitializationTest", {"errors": 1}),
        ]:
            with self.subTest(name=name, counts=counts):
                path = self.report(name, **counts)
                with self.assertRaisesRegex(ValueError, name):
                    artifacts.test_results(self.root)
                path.unlink()

    def test_configured_or_explicitly_required_suite_must_execute(self):
        name = "NativePanicBoundaryTest"
        for required, properties in [(artifacts.RELEASE_SUITES, ["panic.test.library"]), ({name}, [])]:
            with self.subTest(required=required):
                self.report("LibsodiumTest", properties=properties)
                with self.assertRaisesRegex(ValueError, name):
                    artifacts.test_results(self.root, required)
                path = self.report(name, skipped=1)
                with self.assertRaisesRegex(ValueError, name):
                    artifacts.test_results(self.root, required)
                self.report(name, tests=3)
                self.assertEqual(artifacts.test_results(self.root, required)[name], 3)
                path.unlink()


class MacOSDeploymentTargetTest(unittest.TestCase):
    def test_reads_legacy_and_modern_minimum_versions(self):
        legacy = "cmd LC_VERSION_MIN_MACOSX\n version 10.13\n sdk 15.0"
        modern = "cmd LC_BUILD_VERSION\n platform MACOS\n minos 11.0\n sdk 15.0\n tool LD\n version 1234.0"
        for platform, output, minimum in [
            ("macos-x86_64", legacy, "10.13"), ("macos-arm64", modern, "11.0"),
        ]:
            with self.subTest(platform=platform), patch.object(artifacts, "command", return_value=output):
                self.assertEqual(artifacts.macos_minimum_version(platform, "library"), minimum)

    def test_record_rejects_incompatible_or_unknown_minimum(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for platform, output in [
                ("macos-x86_64", "cmd LC_BUILD_VERSION\n platform MACOS\n minos 11.0"),
                ("macos-arm64", "cmd LC_BUILD_VERSION\n platform MACOS\n minos 11.0.1"),
                ("macos-arm64", "cmd LC_BUILD_VERSION\n platform IOS\n minos 11.0"),
                ("macos-x86_64", "cmd LC_VERSION_MIN_MACOSX\n sdk 10.13"),
            ]:
                library = root / "resources" / artifacts.LIBRARIES[platform]
                library.parent.mkdir(parents=True, exist_ok=True)
                cpu = 0x01000007 if platform == "macos-x86_64" else 0x0100000C
                library.write_bytes(struct.pack("<II", 0xFEEDFACF, cpu))
                with self.subTest(output=output), patch.object(artifacts, "command", return_value=output):
                    with self.assertRaisesRegex(ValueError, "baseline|deployment target"):
                        artifacts.record(platform, root)
                    self.assertFalse((root / "artifact").exists())


class GlibcRequirementTest(unittest.TestCase):
    def test_enforces_each_architectures_limit(self):
        for platform, limit, above in [
            ("linux-arm64", "2.17", "2.18"), ("linux-x86_64", "2.17", "2.18"),
        ]:
            with self.subTest(platform=platform):
                with patch.object(artifacts, "command", return_value=f"Name: GLIBC_{limit}\nName: GLIBC_2.9"):
                    self.assertEqual(artifacts.glibc_requirement(platform, "library"), limit)
                with patch.object(artifacts, "command", return_value=f"Name: GLIBC_{above}"):
                    with self.assertRaisesRegex(ValueError, "exceeding baseline"):
                        artifacts.glibc_requirement(platform, "library")

    def test_rejects_unrecognized_requirements(self):
        for output in ["", "Name: GLIBC_2.17\nName: GLIBC_PRIVATE"]:
            with patch.object(artifacts, "command", return_value=output):
                with self.assertRaisesRegex(ValueError, "Unknown glibc requirement"):
                    artifacts.glibc_requirement("linux-arm64", "library")


class JarVerificationTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.jar = self.root / "sdk.jar"
        self.manifest = []
        with ZipFile(self.jar, "w") as jar:
            for platform, path in artifacts.LIBRARIES.items():
                data = platform.encode()
                jar.writestr(path, data)
                self.manifest.append(dict(platform=platform, path=path, sha256=artifacts.digest(data)))

    def verify(self, records):
        (self.root / "native-manifest.json").write_text(json.dumps(records))
        artifacts.verify_jar(self.root, self.jar)

    def test_accepts_complete_manifest_in_any_order(self):
        self.verify(self.manifest[::-1])

    def test_rejects_incomplete_duplicate_or_mismatched_records(self):
        first, *rest = self.manifest
        for records in [[], rest, self.manifest + [first], [rest[0]] + rest,
                        [dict(first, path=rest[0]["path"])] + rest]:
            with self.subTest(records=records), self.assertRaisesRegex(ValueError, "exactly once"):
                self.verify(records)

    def test_rejects_duplicate_jar_entry(self):
        first = self.manifest[0]
        with ZipFile(self.jar, "a") as jar, self.assertWarns(UserWarning):
            jar.writestr(first["path"], first["platform"].encode())
        with self.assertRaisesRegex(ValueError, "exactly the four"):
            self.verify(self.manifest)

    def test_rejects_bad_checksum(self):
        self.manifest[-1]["sha256"] = "incorrect"
        with self.assertRaisesRegex(ValueError, "checksum mismatch"):
            self.verify(self.manifest)


class ArtifactValidationTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for platform, relative in artifacts.LIBRARIES.items():
            header = bytearray(64)
            arm = platform.endswith("arm64")
            if platform.startswith("linux"):
                header[:6] = b"\x7fELF\x02\x01"
                struct.pack_into("<H", header, 18, 183 if arm else 62)
            else:
                header[:4] = b"\xcf\xfa\xed\xfe"
                struct.pack_into("<I", header, 4, 0x0100000C if arm else 0x01000007)
            base = self.root / ("native-" + platform)
            library = base / "resources" / relative
            library.parent.mkdir(parents=True)
            library.write_bytes(header)
            manifest = dict(schema=1, platform=platform, path=relative,
                            sdk_commit="sdk", rust_commit="rust", source_dirty=False,
                            sha256=artifacts.digest(header), rustc="1.91.1",
                            libsodium_version="1.0.15", libsodium_archive_sha256="sodium",
                            java_tests={name: 1 for name in artifacts.RELEASE_SUITES})
            (base / "manifest.json").write_text(json.dumps(manifest))

    def change_manifest(self, **updates):
        path = self.root / "native-linux-arm64/manifest.json"
        value = json.loads(path.read_text())
        value.update(updates)
        path.write_text(json.dumps(value))

    def validate(self):
        return artifacts.validate_artifacts(self.root, "sdk", "rust")

    def test_accepts_complete_matching_set(self):
        self.assertEqual(set(self.validate()), set(artifacts.LIBRARIES))

    def test_rejects_missing_platform(self):
        (self.root / "native-linux-arm64/manifest.json").unlink()
        with self.assertRaisesRegex(ValueError, "Missing platforms"):
            self.validate()

    def test_rejects_mixed_revisions(self):
        for field in ("sdk_commit", "rust_commit"):
            with self.subTest(field=field):
                self.change_manifest(**{field: "different"})
                with self.assertRaisesRegex(ValueError, "Mixed source"):
                    self.validate()
                self.change_manifest(sdk_commit="sdk", rust_commit="rust")

    def test_rejects_wrong_architecture_even_with_matching_checksum(self):
        path = self.root / "native-linux-arm64/resources" / artifacts.LIBRARIES["linux-arm64"]
        data = bytearray(path.read_bytes())
        struct.pack_into("<H", data, 18, 62)
        path.write_bytes(data)
        self.change_manifest(sha256=artifacts.digest(data))
        with self.assertRaisesRegex(ValueError, "architecture mismatch"):
            self.validate()

    def test_rejects_changed_library(self):
        self.change_manifest(sha256="incorrect")
        with self.assertRaisesRegex(ValueError, "checksum"):
            self.validate()

    def test_rejects_dirty_source_or_missing_tests(self):
        self.change_manifest(source_dirty=True)
        with self.assertRaisesRegex(ValueError, "uncommitted source"):
            self.validate()
        self.change_manifest(source_dirty=False, java_tests={})
        with self.assertRaisesRegex(ValueError, "JNI tests"):
            self.validate()

    def test_rejects_unexpected_path(self):
        self.change_manifest(path="../../elsewhere")
        with self.assertRaisesRegex(ValueError, "Unexpected library path"):
            self.validate()


if __name__ == "__main__":
    unittest.main()
