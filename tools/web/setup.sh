#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Install build dependencies in a task-local directory, without modifying the shell.
set -euo pipefail
root=${1:?Expected a fresh toolchain directory}
mkdir -p "$root"
git clone --depth 1 --branch 4.0.22 https://github.com/emscripten-core/emsdk.git "$root/emsdk"
"$root/emsdk/emsdk" install 4.0.22
"$root/emsdk/emsdk" activate 4.0.22
git init "$root/wam-sdk"
git -C "$root/wam-sdk" remote add origin https://github.com/webaudiomodules/sdk.git
git -C "$root/wam-sdk" fetch --depth 1 origin d425ee7ec0479b2a2ee0940374242356997b8ba6
git -C "$root/wam-sdk" checkout --detach FETCH_HEAD
