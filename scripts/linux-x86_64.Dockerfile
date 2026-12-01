FROM rust:1.91.1-bullseye AS rust
FROM maven:3.9.12-eclipse-temurin-8 AS maven
FROM rockylinux:8

RUN dnf -y --setopt=install_weak_deps=False install \
        binutils cmake gcc-c++ git-core java-1.8.0-openjdk-devel make perl python39 \
    && dnf clean all \
    && ln -s /usr/bin/python3.9 /usr/local/bin/python3 \
    && ln -s "$(dirname "$(dirname "$(readlink -f /usr/bin/javac)")")" /opt/jdk8
COPY --from=rust /usr/local/rustup/toolchains/1.91.1-x86_64-unknown-linux-gnu /opt/rust
COPY --from=maven /usr/share/maven /opt/maven
ENV JAVA_HOME=/opt/jdk8 PATH=/opt/rust/bin:/opt/maven/bin:/opt/jdk8/bin:/usr/local/bin:/usr/bin:/bin
