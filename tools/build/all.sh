#!/usr/bin/env bash
# Run after Source/standalone/setup.sh on Linux x86-64.
set -euo pipefail
# Run from the product root.
product=${1:?expected product}
identifier=${2:?expected application bundle ID}
mkdir -p Downloads dist
cd Source
make -j2 vst3
make -j2 MULTI=1 vst3
for target in linux win aarch64 x86_64; do
  standalone/build.sh "$target"
done
../scripts/windows-vst3.sh
../scripts/test.sh
cd standalone
python3 ../vendor/pulso/common/tools/build/package.py "$product" "$identifier" "${@:3}"
