#!/bin/bash
set -eu
# Run from the instrument's Source/standalone directory.
product=${1:?expected product}
target=${2:?expected linux, win, aarch64 or x86_64}
common=../vendor/pulso/common
d="${DEPS:-/tmp/stand}"
export PATH="$d:$PATH"
shift 2
"$d/.venv/bin/python" "$common/tools/generate_includes.py" ../.. --out . "$@"
flags=(-std=c++20 -O2 -I.. -I"$common/include" -I"$d/SDL/include" -fno-exceptions -fno-rtti main.cpp "$common/src/file_drag.cpp")
mkdir -p out
case "$target" in
linux)
"${CXX:-g++}" "${flags[@]}" -I"$d/usr/include" "$d/linux/libSDL2-2.0.so" -l:libX11.so.6 -l:libasound.so.2 -Wl,-rpath,'$ORIGIN' -o "out/${product}";;
win)
objdump -p "$d/win/SDL2.dll" | awk 'BEGIN{print "LIBRARY SDL2.dll\nEXPORTS"} / SDL_[A-Za-z0-9_]+$/{print $NF}' >out/SDL2.def
zig dlltool -m i386:x86-64 -d out/SDL2.def -l out/SDL2.lib
zig c++ -target x86_64-windows-gnu "${flags[@]}" out/SDL2.lib -lwinmm -lshell32 -lole32 -luuid -Wl,--subsystem,windows -s -o "out/${product}.exe";;
aarch64|x86_64)
zig c++ -target "$target-macos.11.0" "${flags[@]}" -L"$d/mac" -lSDL2 -Wl,-headerpad,0x400 -Wl,-rpath,@executable_path/../Frameworks -s -o "out/${product}-$target";;
*) echo "Unknown target $target" >&2; exit 2;;
esac
