#!/usr/bin/env bash
# Builds TextResources.dll and TextPacker.exe in release/EXE with MinGW-w64.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
FLAGS=(-static -s -Wl,--no-insert-timestamp -std=c++17 -O2 -Wall -Wextra -DWIN32_LEAN_AND_MEAN -DNOMINMAX "-ffile-prefix-map=$PWD=.")
mkdir -p build
i686-w64-mingw32-windres -I tools tools/text_packer.rc build/text_packer_rc.o
i686-w64-mingw32-g++ -shared "${FLAGS[@]}" src/*.cpp -o release/EXE/TextResources.dll
i686-w64-mingw32-g++ -municode "${FLAGS[@]}" tools/text_packer.cpp build/text_packer_rc.o src/files.cpp src/text_file.cpp -o release/EXE/TextPacker.exe
ls -l release/EXE
