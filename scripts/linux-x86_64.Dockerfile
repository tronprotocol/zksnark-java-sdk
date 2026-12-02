FROM rust:1.91.1-bullseye AS rust
FROM maven:3.9.12-eclipse-temurin-8 AS maven
FROM quay.io/pypa/manylinux2014_x86_64@sha256:e41a4e96b1e908740d0664bcaba34455a81c7219f0c0b3e093abdc058a52f551

COPY --from=rust /usr/local/rustup/toolchains/1.91.1-x86_64-unknown-linux-gnu /opt/rust
COPY --from=maven /usr/share/maven /opt/maven
COPY --from=maven /opt/java/openjdk /opt/jdk8
ENV JAVA_HOME=/opt/jdk8 PATH=/opt/rust/bin:/opt/maven/bin:/opt/jdk8/bin:/opt/python/cp311-cp311/bin:${PATH}
RUN test "$(getconf GNU_LIBC_VERSION)" = "glibc 2.17" && cmake --version && cargo --version && mvn --version
