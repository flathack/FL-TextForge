# FL-TextResources

Names (`ids_name`) and infocards (`ids_info`) for Freelancer (2003) from a plain TXT file,
instead of editing resource DLLs with extra tools.

![Infocard from the TXT file](docs/infocard.png)

## Installation

Download one of the two packages from the [latest release](https://github.com/flathack/FL-TextResources/releases/latest).
Each contains its own instructions.

| Package | Installation |
|---|---|
| `FL-TextResources-v…-Manual.zip` | Copy `EXE` into the Freelancer folder and add one line to `freelancer.ini` |
| `FL-TextResources-v…-FLMM.zip.flmod` | Open with Freelancer Mod Manager and activate, the entry is added automatically |

For the manual version, this line goes at the **end** of `[Resources]` in `EXE\freelancer.ini`:

```ini
DLL = TextResources.dll
```

Freelancer assigns the numbers in the order of the DLLs. If you insert the line further up, the
numbers of all DLLs after it shift.

With FLMM, always edit the TXT file in `mods\FL-TextResources\EXE\`, and deactivate the mod while you do.
The copy in the game folder is read-only and is deleted when the mod is deactivated.

## The TXT file

```ini
; Comment (only on a line of its own)

[names]
458753 = Eagle Mk II
196766 = Planet New Manhattan

[infocard 458755]
<center><b>Eagle Mk II</b></center>

Every line becomes a paragraph.
<color=#FF8000>For licensed pilots only.</color>
```

The number is the same as in the INI files:

- **Existing number:** replaces the original text, no matter which DLL it comes from.
- **New number:** adds a text, e.g. `ids_name = 458753` in `shiparch.ini`.

After the game has started, `EXE\TextResources.log` lists the free numbers. With the six original DLLs
these are 458753 to 524287. Names and infocards are numbered separately, but you should still use each
number only once: in some places the game shows one when the other is missing.

| In infocards | Effect |
|---|---|
| `<b>` `<i>` `<u>` | bold, italic, underlined, each closed with `</b>` etc. |
| `<color=#RRGGBB>` … `</color>` | text color |
| `<center>` … `</center>`, `<right>` … `</right>` | alignment, applies to whole lines |
| Text starts with `<RDL>` or `<?xml` | used unchanged as original XML |

In names, `\n` creates a line break. The file can be UTF-8, UTF-16 or Windows-1252.

**Several files:** all `*.txt` files in the folder `EXE\TextResources\` are read as well, in alphabetical order.
If a number appears more than once, the last one wins.

**Your own name:** you can rename the DLL and the TXT file (`MyMod.dll` + `MyMod.txt`). This way several mods
can each use their own copy with their own range of numbers.

**Mistakes** in the TXT file are listed in the log file as `PROBLEM:` with their line number.

## Limitations

- FLServer needs the same files and the same line, otherwise the server does not know the new names.
  It uses the same functions as the client, but this has not been tested with FLServer yet.
- Editors such as FLAtlas and server tools that read resource DLLs directly do not see the texts from the TXT file.
- The same applies to plugins that fetch texts with `LoadString` instead of the game's own functions.
- Changes take effect only after a restart.
- Freelancer remakes that load resource DLLs only as data do not run the DLL.

## How it works

Freelancer and FLServer fetch every text with `FindResourceExA`, `SizeofResource` and `LoadResource`.
When it loads, the DLL replaces these imports of the EXE and supplies its own data for the numbers from the TXT file.
Everything else goes to Windows unchanged. There are no fixed memory addresses and no modified game files.

| File | Contents |
|---|---|
| `src/text_file.*` | reads the TXT file, creates the infocard XML (no Windows code, can be tested natively) |
| `src/resource_hook.*` | redirects the imports, supplies the texts |
| `src/dllmain.cpp` | finds the files, writes the log |
| `packages/` | instructions and `script.xml` for the packages |

FLMM itself copies every DLL of a mod to `EXE` and adds it to `[Resources]`. Two details of the FLMM package
come from testing with FLMM 1.31:

- The DLL is in the mod's main folder. Inside the mod's `EXE` folder, FLMM skipped the entry when the mod was activated again.
- `script.xml` appends a comment to `freelancer.ini`. Without it, the entry stayed behind if FLMM had been
  restarted before the mod was deactivated.

```sh
./build.sh       # MinGW-w64, creates release/EXE/TextResources.dll
./package.sh     # builds both packages into dist/, takes the version as argument
tests/run.sh     # parser natively, then the DLL under Wine
```

With Visual Studio: `cmake -S . -B build -A Win32 && cmake --build build --config Release` (not tested yet).

## License

[MIT](LICENSE)
