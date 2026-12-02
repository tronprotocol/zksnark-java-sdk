FROM rust:1.91.1-bullseye AS rust
FROM maven:3.9.12-eclipse-temurin-8 AS maven
FROM quay.io/pypa/manylinux2014_aarch64@sha256:d89ab181c09f5a25372e3c4afa0e2d08e17f0a9feb5d94d94194b5fd9f5dcace

COPY --from=rust /usr/local/rustup/toolchains/1.91.1-aarch64-unknown-linux-gnu /opt/rust
COPY --from=maven /usr/share/maven /opt/maven
COPY --from=maven /opt/java/openjdk /opt/jdk8
ENV JAVA_HOME=/opt/jdk8 PATH=/opt/rust/bin:/opt/maven/bin:/opt/jdk8/bin:/opt/python/cp311-cp311/bin:${PATH}
RUN test "$(getconf GNU_LIBC_VERSION)" = "glibc 2.17" && cmake --version && cargo --version && mvn --version
