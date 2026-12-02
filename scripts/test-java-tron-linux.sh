#!/usr/bin/env bash
set -euo pipefail

sdk=$(realpath "${1:?expected SDK JAR}")
node=$(realpath "${2:?expected FullNode JAR}")
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
python3 scripts/native_artifacts.py check-jar-glibc "$sdk"
javac -cp "$sdk:$node" -d "$scratch" scripts/SaplingStartupSmoke.java
for image in rockylinux:8 debian:bullseye-slim; do
  echo "Checking java-tron startup in $image"
  docker run --rm --network none --platform linux/amd64 \
    -v "$JAVA_HOME:/jdk:ro" -v "$sdk:/test/sdk.jar:ro" -v "$node:/test/node.jar:ro" \
    -v "$scratch/SaplingStartupSmoke.class:/test/SaplingStartupSmoke.class:ro" \
    -w /tmp "$image" /jdk/bin/java -cp /test/sdk.jar:/test/node.jar:/test SaplingStartupSmoke /test/sdk.jar
done
