#!/usr/bin/env bash
# Builds release/EXE/TextResources.dll with MinGW-w64.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
i686-w64-mingw32-g++ -shared -static -s -Wl,--no-insert-timestamp -std=c++17 -O2 -Wall -Wextra -DWIN32_LEAN_AND_MEAN -DNOMINMAX \
    -ffile-prefix-map="$PWD"=. src/*.cpp -o release/EXE/TextResources.dll
ls -l release/EXE/TextResources.dll
