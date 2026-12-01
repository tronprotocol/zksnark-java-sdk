# libzksnark
a zksnark jni library

## Native CI builds

The [native build workflow](.github/workflows/native-build.yml) builds and tests
JNI libraries for Linux and macOS on x86_64 and ARM64, then packages all four
in one SDK JAR. Pull request artifacts are for verification only.

On Linux x86_64, CI tests java-tron `develop` Sapling startup with the packaged
JAR on Rocky Linux 8 and Debian 11 (JDK 8). macOS builds target 10.13 on Intel
and 11.0 on ARM64. Both run their tests on macOS 15.

To build and test locally, run `bash scripts/build-native.sh macos-x86_64`,
replacing `macos-x86_64` with your host platform.

## Maven release verification

Maven's `-Prelease` profile defaults to the JNI libraries in `src/main/resources`.
Before signing, obtain `native-manifest.json` from a successful native build in
`tronprotocol/zksnark-java-sdk` for the exact commit on the protected release
branch or tag. Compare the SHA-256 of all four JNI libraries in the final Maven
JAR against that manifest, then sign and publish the same JAR.

```bash
python3 scripts/native_artifacts.py verify-jar <manifest-directory> <final-jar>
```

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
