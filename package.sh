#!/usr/bin/env bash
# Builds the two downloads in dist/: one to copy by hand, one for Freelancer Mod Manager.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
VERSION="${1:-1.0.0}"
./build.sh
rm -rf dist && mkdir -p dist/manual/EXE dist/flmm/FL-TextResources/EXE

# Windows line ends; a BOM so that old Notepad versions read the umlauts
windows() { printf '\xEF\xBB\xBF'; sed -e '/^@TEXTS@$/{r packages/texts.txt' -e 'd}' "$1" | sed 's/$/\r/'; }

for target in dist/manual dist/flmm/FL-TextResources; do
    cp release/EXE/TextResources.dll "$target/EXE/"
    windows release/EXE/TextResources.txt > "$target/EXE/TextResources.txt"
done
windows packages/manual/TextResources-LIESMICH.txt > dist/manual/TextResources-LIESMICH.txt
windows packages/flmm/readme.txt > dist/flmm/FL-TextResources/readme.txt
sed 's/$/\r/' packages/flmm/script.xml > dist/flmm/FL-TextResources/script.xml # FLMM 1.31 accepts neither BOM nor XML declaration

(cd dist/manual && python3 -m zipfile -c "../FL-TextResources-v$VERSION-Manual.zip" *)
(cd dist/flmm && python3 -m zipfile -c "../FL-TextResources-v$VERSION-FLMM.zip.flmod" FL-TextResources)
rm -r dist/manual dist/flmm
ls -l dist
