#!/bin/bash
# Prepare the cross-build dependencies outside the served project.
set -eu
base="$(cd "$(dirname "$0")" && pwd)"
d="${DEPS:-/tmp/stand}"
mkdir -p "$d"
cd "$d"
uv venv --python 3.12
uv pip install ziglang==0.14.1 pillow==13.0.0 fonttools==4.69.1
ln -s "$PWD"/.venv/lib/python*/site-packages/ziglang/zig zig
for delay in 0 5 15 30; do
    sleep "$delay"
    if git clone --depth 1 --branch release-2.32.10 https://github.com/libsdl-org/SDL.git; then break; fi
done
test -f SDL/include/SDL.h
python3 "$base/deps.py"
cp mac/SDL2 mac/libSDL2.dylib
apt download libasound2-dev
dpkg-deb -x libasound2-dev_*.deb .
curl -fsSL --retry 4 --retry-all-errors https://github.com/indygreg/apple-platform-rs/releases/download/apple-codesign/0.29.0/apple-codesign-0.29.0-x86_64-unknown-linux-musl.tar.gz -o sign.tgz
echo "dbe85cedd8ee4217b64e9a0e4c2aef92ab8bcaaa41f20bde99781ff02e600002  sign.tgz" | sha256sum -c -
tar xzf sign.tgz
