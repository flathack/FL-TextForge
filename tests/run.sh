#!/usr/bin/env bash
# Native parser test, then the real DLL and TextPacker.exe under Wine in a throwaway folder. Run ./build.sh first.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
T="$(mktemp -d)"
PACKER="$PWD/../release/EXE/TextPacker.exe"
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
printf '[names]\n65537 = New ä\n131073 = replaced\n[infocard 65540]\nCard\n[infocard 131077]\nnew card\n' > TextResources.txt
mkdir TextResources && printf '[names]\n131071 = last\n393217 = nowhere\n' > TextResources/more.txt
printf '[names]\n196609 = other mod\n131075 = by other\n' > OtherMod.txt

export WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml='
wine hook_test.exe
grep -q 'Free IDs for new texts: 65537 to 131071' TextResources.log
grep -q 'PROBLEM: ID 393217 belongs to no DLL' TextResources.log
cat TextResources.log

# TextPacker.exe. expect <exit code> <text in the output> <arguments>
expect() {
    local code=0
    wine TextPacker.exe "${@:3}" > packer.out || code=$?
    [ "$code" = "$1" ] && grep -q "$2" packer.out || { echo "TextPacker ${*:3}: exit code $code"; cat packer.out; exit 1; }
}
cp "$PACKER" .
sums="$(sha256sum *.dll)"

# All texts of the game: 393217 belongs to no DLL
expect 1 'ID 393217 belongs to no DLL'
mkdir static && cp resources.dll original.dll hook_test.exe static/ && cp packed/*.dll static/
(cd static && ls && wine hook_test.exe packed)

# A DLL listed twice keeps its texts, and nothing is left over from the run before
mkdir twice && cp resources.dll original.dll TextResources.dll "$PACKER" twice/
printf '[Resources]\nDLL = TextResources.dll\nDLL = original.dll\nDLL = TextResources.dll\n' > twice/freelancer.ini
printf '[names]\n65537 = one\n131073 = two\n' > twice/TextResources.txt
expect 1 'listed twice' twice
grep -q '1 problem(s)' packer.out
[ -e twice/packed/original.dll ] && grep -qaP 'o\x00n\x00e\x00' twice/packed/TextResources.dll
printf '[names]\n65537 = one\n' > twice/TextResources.txt
expect 1 'TextResources.dll: 1 names' twice
[ ! -e twice/packed/original.dll ]

# A new DLL, then its texts in another DLL
rm -r packed && printf '[names]\n65537 = first\n65568 = second\n[infocard 65541]\ncard\n' > new.txt
expect 0 'DLL line 1' new.txt
expect 2 'original.dll already contains other texts for these numbers: 65537, 65568, 65541' new.txt original.dll
[ ! -e packed/original.dll ]
expect 0 'add 65536 to every number' new.txt original.dll --replace
printf '[names]\n5 = free\n' > free.txt
expect 0 'add 131072 to every number' free.txt original.dll
expect 2 'belong to several DLLs' TextResources.txt
expect 2 'Cannot read' missing.txt

[ "$sums" = "$(sha256sum *.dll)" ] # nothing outside of "packed" was changed
echo 'TextPacker: OK'
