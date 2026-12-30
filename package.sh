#!/usr/bin/env bash
# Builds the downloads in dist/: one to copy by hand, one for Freelancer Mod Manager, and TextPacker.exe on its own.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
VERSION="${1:-1.1.0}"
./build.sh
rm -rf dist && mkdir -p dist/manual/EXE dist/flmm/FL-TextResources/EXE

# Windows line ends; a BOM so that old Notepad versions save added accents as UTF-8
windows() { printf '\xEF\xBB\xBF'; sed -e '/^@TEXTS@$/{r packages/texts.txt' -e 'd}' "$1" | sed 's/$/\r/'; }

for target in dist/manual dist/flmm/FL-TextResources; do
    windows release/EXE/TextResources.txt > "$target/EXE/TextResources.txt"
done
cp release/EXE/TextResources.dll release/EXE/TextPacker.exe dist/manual/EXE/
cp release/EXE/TextPacker.exe dist/
cp release/EXE/TextResources.dll dist/flmm/FL-TextResources/ # not in EXE: FLMM 1.31 then often forgets the [Resources] entry
windows packages/manual/TextResources-README.txt > dist/manual/TextResources-README.txt
windows packages/flmm/readme.txt > dist/flmm/FL-TextResources/readme.txt
sed 's/$/\r/' packages/flmm/script.xml > dist/flmm/FL-TextResources/script.xml # FLMM 1.31 accepts neither BOM nor XML declaration

(cd dist/manual && python3 -m zipfile -c "../FL-TextResources-v$VERSION-Manual.zip" *)
(cd dist/flmm && python3 -m zipfile -c "../FL-TextResources-v$VERSION-FLMM.zip.flmod" FL-TextResources)
rm -r dist/manual dist/flmm
ls -l dist
