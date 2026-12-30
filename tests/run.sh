#!/usr/bin/env bash
# Native parser test, then the real DLL under Wine in a throwaway folder. Run ./build.sh first.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
T="$(mktemp -d)"
export WINEPREFIX="$T/prefix"
trap 'wineserver -k 2>/dev/null || true; wineserver -w; rm -rf "$T"' EXIT

g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined text_file_test.cpp ../src/text_file.cpp -o "$T/text_file_test"
"$T/text_file_test" ../release/EXE/TextResources.txt

i686-w64-mingw32-g++ -static -std=c++17 -Wall -Wextra hook_test.cpp -o "$T/hook_test.exe"
printf '\xff\xfe<\0R\0D\0L\0/\0>\0' > "$T/card.htm"
printf 'STRINGTABLE { 1 "ui" }\n' > "$T/resources.rc"
printf 'STRINGTABLE { 1 "one" 2 "two" 3 "three" 32 "far" }\n5 HTML "card.htm"\n6 HTML "card.htm"\n' > "$T/original.rc"
cp ../release/EXE/TextResources.dll "$T/"
cp ../release/EXE/TextResources.dll "$T/OtherMod.dll"
cd "$T"
for name in resources original; do
    i686-w64-mingw32-windres "$name.rc" "$name.o"
    i686-w64-mingw32-gcc -shared -nostdlib -Wl,-e,0 "$name.o" -o "$name.dll"
done
printf '[Resources]\nDLL = TextResources.dll\nDLL = original.dll ; text\nDLL = OtherMod.dll\n' > freelancer.ini
printf '[names]\n65537 = Neu ä\n131073 = replaced\n[infocard 65540]\nKarte\n[infocard 131077]\nnew card\n' > TextResources.txt
mkdir TextResources && printf '[names]\n131071 = last\n393217 = nowhere\n' > TextResources/more.txt
printf '[names]\n196609 = other mod\n131075 = by other\n' > OtherMod.txt

WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml=' wine hook_test.exe
grep -q 'Free IDs for new texts: 65537 to 131071' TextResources.log
grep -q 'PROBLEM: ID 393217 belongs to no DLL' TextResources.log
cat TextResources.log
