# libzksnark
a zksnark jni library

## Native CI builds

`.github/workflows/native-build.yml` builds and tests four native libraries in
parallel, then assembles one SDK JAR after all four jobs pass:

| Platform | Runner | Resource directory |
|----------|--------|--------------------|
| Linux x86_64 | `ubuntu-22.04` | `linux64` |
| Linux ARM64 | `ubuntu-22.04-arm` | `linux64/aarch64` |
| macOS x86_64 | `macos-15-intel` | `osx64` |
| macOS ARM64 | `macos-15` | `osx64/aarch64` |

Each job builds Rust with `--locked`, builds the SHA-256-verified libsodium
1.0.15 release, generates JNI headers, and runs Rust and Java regression tests.
Maven's `native.resource.directory` property isolates tests from the prebuilt
libraries committed in this repository. The scripts never replace those files.

Release artifacts require complete Surefire results for `LibrustzcashTest` and
`LibsodiumTest`. Initialization, panic-boundary and proving-resource suites can
skip as a whole when their dedicated native libraries are absent. Configuring a
test library makes its suite mandatory. A dedicated job can also require its
suite explicitly, so a missing library setting or report fails validation:

```bash
python3 scripts/native_artifacts.py check-tests target/surefire-reports --require NativeInitializationTest
```

To run the same native job locally with JDK 8 and the required build tools:

```bash
bash scripts/build-native.sh macos-x86_64
# Other native hosts: macos-arm64, linux-x86_64, linux-arm64
```

`LIBSODIUM_ARCHIVE=/absolute/path/to/libsodium-1.0.15.tar.gz` can reuse an offline
archive; the same checksum is required. Build outputs and logs are under
`cpp/build/ci-<platform>/`. `scripts/setup-ci-tools.sh` installs CI tools only on
disposable GitHub runners; it is not a local workstation installer.

Each `native-<platform>` Actions artifact contains only its newly built library
and a manifest recording source commits, architecture, JNI exports, toolchain,
dependency checksum, library checksum, and Java test counts. Packaging rejects
missing platforms, mixed revisions, uncommitted sources, and mismatched hashes.
The final `zksnark-java-sdk-all-platforms` artifact contains the JAR and the four
build manifests. Diagnostic artifacts are uploaded even if a job fails.

The Linux x86-64 job builds on Rocky Linux 8 (glibc 2.28). After packaging,
CI checks the final JAR's glibc symbol requirements and runs Sapling startup
initialization from java-tron's `develop` branch with its production parameters
on Rocky Linux 8 and Debian 11, using JDK 8. Linux ARM64 builds on Ubuntu 22.04.
macOS builds target 10.13 on Intel and 11.0 on ARM64. Before uploading each
library, CI reads the minimum OS version from the Mach-O binary, rejects versions
above the corresponding target, and records the value in the manifest. Runtime
tests for both architectures run on macOS 15.
No release or Maven publication runs automatically.

# Pull source
```
$ git clone git@github.com:tronprotocol/zksnark-java-sdk.git --recursive
```
OR
```
$ git clone git@github.com:tronprotocol/zksnark-java-sdk.git
$ git submodule update --init --recursive
```

# Required

    cmake (version >= 3.16)

    cargo

    libtool

    automake

    mvn

    jdk8(need JAVA_HOME set)

# for m1
```shell
 cd cpp && mkdir build && cd build
 CC=cc cmake ..
 make 
```
