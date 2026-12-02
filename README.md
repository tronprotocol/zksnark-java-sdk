# zksnark-java-sdk

Java bindings for the native cryptography used by java-tron's shielded
transactions. The SDK exposes Sapling proof generation and verification, ZIP32
key derivation, and libsodium operations through JNI. Its JAR bundles a native
library for each supported platform. The Java wrappers load the library for the
running JVM.

## Build the SDK JAR

Use JDK 8 and Maven 3.9 (CI uses 3.9.12). Set `JAVA_HOME` to your JDK and
check that `mvn -version` reports Java 8. Clone the repository with its Rust
submodule, then build the JAR from the repository root.

```bash
git clone --branch develop --recurse-submodules https://github.com/tronprotocol/zksnark-java-sdk.git
cd zksnark-java-sdk
mvn clean package
```

This runs the Java tests and builds `target/zksnark-java-sdk-1.0.0.jar` with the
four prebuilt JNI libraries in `src/main/resources/META-INF/native/`. For a Java
project that depends on this checkout, run `mvn install` and use the Maven
coordinate `io.github.tronprotocol:zksnark-java-sdk:1.0.0`.

The [Sapling tests](src/test/java/org/tron/common/zksnark/LibrustzcashTest.java)
show parameter initialization, proof generation, and verification. The
[libsodium tests](src/test/java/org/tron/common/zksnark/LibsodiumTest.java)
show hashing and authenticated encryption. The Sapling parameter files used by
these tests are in `src/test/resources/params/`. Applications that generate
proofs supply the Sapling parameter files and their expected hashes.

## Rebuild the native library

Use this path when changing the JNI bridge in `cpp/` or the pinned Rust
submodule in `rust/librustzcash/`. In addition to JDK 8 and Maven, install
CMake 3.16 or newer, Make, a C/C++ toolchain, Python 3.7 or newer, and Rust
with Cargo. The repository pins Rust 1.91.1 in [rust-toolchain.toml](rust-toolchain.toml).
On macOS, install the Xcode Command Line Tools. Use a JDK that matches the build
architecture.

Run the native build on the matching host. This example uses Apple Silicon.

```bash
git submodule update --init --recursive
bash scripts/build-native.sh macos-arm64
```

The script builds Rust, libsodium, and the JNI bridge, then runs the Rust and
Java tests against the new build. It writes the library and its manifest under
`cpp/build/ci-<platform>/artifact/` and the build and test logs alongside that
directory. CMake downloads and verifies libsodium 1.0.15. To reuse a local
archive, set `LIBSODIUM_ARCHIVE` to its absolute path.

| Build argument | CI environment and compatibility checks |
| --- | --- |
| `linux-x86_64` | Builds and runs the JNI tests in manylinux2014 with glibc 2.17. Tests java-tron `develop` Sapling startup with the final JAR on Rocky Linux 8 and Debian 11. |
| `linux-arm64` | Builds and runs the JNI tests in a manylinux2014 ARM64 container with glibc 2.17. CI also checks this limit in the final JAR. |
| `macos-x86_64` | Targets macOS 10.13 and runs tests on macOS 15 Intel. |
| `macos-arm64` | Targets macOS 11.0 and runs tests on macOS 15 Apple Silicon. |

The original Linux x86-64 library imported glibc symbols up to `GLIBC_2.4`.
Rebuilt x86-64 libraries target glibc 2.17, the minimum supported by the pinned
Rust toolchain on this architecture. CI checks the Linux libraries in the final JAR.

## Native CI builds

The [native build workflow](.github/workflows/native-build.yml) builds all four
platforms and checks each packaged library against its SHA-256 manifest entry.
Download `zksnark-java-sdk-all-platforms` from a successful run for the JAR and
`native-manifest.json`. Pull request artifacts are for verification only.

## Maven release verification

The `-Prelease` profile also defaults to the prebuilt JNI libraries. Before
signing, obtain `native-manifest.json` from the successful native build in
`tronprotocol/zksnark-java-sdk` for the exact commit on the protected release
branch or tag. Run the following from the repository root, passing the directory
containing that manifest and the final Maven JAR intended for publication.

```bash
python3 scripts/native_artifacts.py verify-jar path/to/manifest-directory path/to/final.jar
```

The check compares all four JNI entries with the manifest by path and SHA-256.
After it succeeds, sign and publish that same JAR.
