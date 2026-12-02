#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
cd "$repo_root"
artifacts=${1:?Usage: package-native.sh <downloaded-artifacts-directory>}
package_root="$repo_root/cpp/build/ci-package"
python3 scripts/native_artifacts.py assemble "$artifacts" "$package_root"
mvn -B "-Dnative.resource.directory=$package_root/resources" clean package
mvn -q org.apache.maven.plugins:maven-help-plugin:3.5.1:evaluate \
  -Dexpression=project.build.finalName "-Doutput=$package_root/final-name.txt"
jar_path="target/$(cat "$package_root/final-name.txt").jar"
python3 scripts/native_artifacts.py verify-jar "$package_root" "$jar_path"
cp "$package_root/native-manifest.json" target/native-manifest.json
if [[ -n "${GITHUB_OUTPUT:-}" ]]; then
  printf 'jar_path=%s\n' "$jar_path" >> "$GITHUB_OUTPUT"
fi
