#!/usr/bin/env bash
set -euo pipefail

sdk=$(realpath "${1:?expected SDK JAR}")
node=$(realpath "${2:?expected FullNode JAR}")
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
unzip -p "$sdk" META-INF/native/linux64/libzksnarkjni.so > "$scratch/libzksnarkjni.so"
readelf --version-info --wide "$scratch/libzksnarkjni.so" > "$scratch/versions"
required=$(grep -oE 'Name: GLIBC_[0-9]+(\.[0-9]+)+' "$scratch/versions" |
  cut -d_ -f2 | sort -Vu | tail -1)
echo "Highest required glibc version in the packaged x86-64 library: $required"
if [[ $(printf '%s\n' "$required" 2.28 | sort -V | tail -1) != 2.28 ]]; then
  echo "The packaged x86-64 library exceeds the Rocky 8 glibc baseline" >&2
  exit 1
fi
javac -cp "$sdk:$node" -d "$scratch" scripts/SaplingStartupSmoke.java
for image in rockylinux:8 debian:bullseye-slim; do
  echo "Checking java-tron startup in $image"
  docker run --rm --network none --platform linux/amd64 \
    -v "$JAVA_HOME:/jdk:ro" -v "$sdk:/test/sdk.jar:ro" -v "$node:/test/node.jar:ro" \
    -v "$scratch/SaplingStartupSmoke.class:/test/SaplingStartupSmoke.class:ro" \
    -w /tmp "$image" /jdk/bin/java -cp /test/sdk.jar:/test/node.jar:/test SaplingStartupSmoke /test/sdk.jar
done
