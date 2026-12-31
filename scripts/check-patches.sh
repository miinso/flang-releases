#!/usr/bin/env bash
# applies the patches to the source of each llvm version that we build, and builds nothing.
# usage: check-patches.sh
set -euo pipefail

cd "$(dirname "$0")/.."
repo="$PWD"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
failed=0

versions="$(python3 -c '
import json
for v in json.load(open("versions-matrix.json"))["versions"]:
    print(v["llvm_version"], v["patches_dir"])' | tr -d '\r')" # python on windows ends its lines with \r

while read -r version dir; do
  echo "LLVM $version, $dir"
  source="$tmp/$version"
  # only the files that the patches touch, llvm is large
  git clone -q --depth=1 --filter=blob:none --no-checkout --branch "llvmorg-$version" \
    https://github.com/llvm/llvm-project "$source"
  sed -n 's|^--- a/|/|p' "$dir"/*.patch | sort -u | git -C "$source" sparse-checkout set --no-cone --stdin
  git -C "$source" -c advice.detachedHead=false checkout -q
  for patch in "$dir"/*.patch; do
    if git -C "$source" apply "$repo/$patch"; then
      echo "  $(basename "$patch"): ok"
    else
      echo "::error file=$patch::does not apply to LLVM $version"
      failed=1
    fi
  done
done <<< "$versions"
exit "$failed"
