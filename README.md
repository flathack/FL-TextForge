# FL TextForge

**For Freelancer (2003) modders: write names and infocards in a TXT file, restart the game, done.**
No IDS editor and no resource DLLs to rebuild while you work on your mod. When the mod is finished, `TextPacker.exe`
turns the TXT file into ordinary resource DLLs.

```ini
[names]
458753 = Eagle Mk II

[infocard 458754]
<center><b>Eagle Mk II</b></center>

Fast, light and <color=#FF8000>expensive</color>.
```

![Infocard from the TXT file](docs/infocard.png)

## Upgrading from FL-TextResources

Back up your custom TXT files, the optional text folder and `freelancer.ini` first.
For a manual install, replace `TextResources.dll` with `TextForge.dll` in the same
`[Resources]` slot. Rename your existing `TextResources.txt` and optional `TextResources`
folder to `TextForge.txt` and `TextForge`. Keep your own texts instead of overwriting them
with the sample. For FLMM, deactivate the old mod first, migrate your texts into the new
mod folder and activate FL TextForge in the same order. Do not load both versions.
Check the ID range in `TextForge.log` before editing your INIs.

## Quick start

1. Download `FL-TextForge-v…-Manual.zip` from the [latest release](https://github.com/flathack/FL-TextForge/releases/latest)
   and copy its `EXE` folder into your Freelancer folder.
2. Add this as the **last** DLL line of `[Resources]` in `EXE\freelancer.ini`:

   ```ini
   DLL = TextForge.dll
   ```

3. Start the game once. `EXE\TextForge.log` now tells you which numbers are free, for example
   `Free IDs for new texts: 458753 to 524287`.
4. Write your texts in `EXE\TextForge.txt` and use the numbers in your INI files:

   ```ini
   [Ship]
   nickname = eagle_mk2
   ids_name = 458753
   ids_info = 458754
   ```

5. Restart the game to see the changes.

If no log file appears, the line in `freelancer.ini` is missing or the folder is write-protected, as below `C:\Program Files`.
Keep a Freelancer copy for modding somewhere else, for example in `C:\Games`.

Mistakes in the TXT file are listed in `TextForge.log` as `PROBLEM:` with their line number.

If you use Freelancer Mod Manager, take the `…-FLMM.zip.flmod` package instead. It adds the line to `freelancer.ini`
for you. Edit the TXT file in `mods\FL-TextForge\EXE\` while the mod is deactivated, the copy in the game folder is read-only.

## Writing texts

- **New number:** adds a text.
- **Existing number:** replaces the original text, no matter which DLL it is in. `196766 = Planet New Manhattan` is all it takes.
- Use each number only once, for a name or for an infocard. In some places the game shows one when the other is missing.
- Lines starting with `;` are comments. The file can be UTF-8, UTF-16 or Windows-1252.

| In infocards | Effect |
|---|---|
| New line | new paragraph |
| `<b>` `<i>` `<u>` | bold, italic, underlined, each closed with `</b>` etc. |
| `<color=#RRGGBB>` … `</color>` | text color |
| `<center>` … `</center>`, `<right>` … `</right>` | alignment, applies to whole lines |
| Text starts with `<RDL>` or `<?xml` | used unchanged as original XML |

In names, `\n` creates a line break.

**Splitting large mods:** all `*.txt` files in the folder `EXE\TextForge\` are read as well, in alphabetical order,
for example `ships.txt` and `bases.txt`. If a number appears more than once, the last one wins.

**Your own name:** rename the DLL and the TXT file together (`MyMod.dll` + `MyMod.txt`) and list that name in `freelancer.ini`.

## Finishing the mod: TextPacker

`TextPacker.exe` turns the TXT file into ordinary resource DLLs, which also work with editors and server tools.
It is in the manual package and available as a single download. The result is always written to a new folder `packed`,
your existing DLLs are not changed.

### Everything in one go

Double-click `TextPacker.exe` in the `EXE` folder. It reads `freelancer.ini` and puts every text into the DLL its number belongs to:

```
packed\TextForge.dll     your new texts, now an ordinary DLL
packed\NameResources.dll     the original DLL with the names you replaced
```

Ship the DLLs from `packed` with your mod and leave out the TXT file. **No number changes** and the line in
`freelancer.ini` stays the same. Keep the TXT file and the original `TextForge.dll` for the next version of your mod.

### Single files

| Drag onto `TextPacker.exe` | Result |
|---|---|
| `MyMod.txt` | a new DLL, `packed\MyMod.dll` |
| `MyMod.txt` and `Other.dll` together | a copy of `Other.dll` with your texts added, `packed\Other.dll` |

The second way can move texts to a different position in `[Resources]`, which changes their numbers. If a `freelancer.ini` is next to the DLL,
TextPacker tells you by how much. It stops if the DLL already contains other texts for these numbers, unless you
add `--replace` on the command line.

For scripts: `TextPacker.exe <folder with freelancer.ini>` or `TextPacker.exe MyMod.txt [Other.dll] [--replace]`.
The exit code is 0 if everything worked, 1 if there were problems (they are listed) and 2 if TextPacker had to stop.

You can also ship the mod with `TextForge.dll` and the TXT file as they are. The original DLLs then stay untouched,
and players can edit the texts.

**Shipping with FLMM:** put your new DLL into the main folder of your mod, not into its `EXE` folder. FLMM copies it to
`EXE` and adds it to `[Resources]`. Also copy the `<data>` entry from [our script.xml](packages/flmm/script.xml), otherwise the line
can stay behind when the mod is deactivated. [How it works](#how-it-works) has the details.

## Limitations

- FLServer needs the same files and the same line, otherwise the server does not know the new names.
- As long as the texts are in the TXT file, programs that read resource DLLs directly do not see them, for example FLAtlas and
  server tools. The same applies to plugins that use `LoadString`. DLLs made by TextPacker do not have this limitation.
- Changes take effect only after a restart.
- Freelancer remakes that load resource DLLs only as data do not run `TextForge.dll`. Use DLLs made by TextPacker there.
- Tested under Wine with the original game, FLServer, HD Edition, the data of Crossfire 2.0 (without its launcher) and FLMM 1.31.
  Reports from real Windows are welcome. Windows 10 or newer is recommended, older versions need the Universal C Runtime update.

## How it works

Freelancer and FLServer fetch every text with `FindResourceExA`, `SizeofResource` and `LoadResource`.
When it loads, the DLL replaces these imports of the EXE and supplies its own data for the numbers from the TXT file.
Everything else goes to Windows unchanged. There are no fixed memory addresses and no modified game files.

| File | Contents |
|---|---|
| `src/text_file.*` | reads the TXT file, creates the infocard XML (no Windows code, can be tested natively) |
| `src/resource_hook.*` | redirects the imports, supplies the texts |
| `src/dllmain.cpp` | starts the DLL, writes the log |
| `tools/text_packer.*` | TextPacker.exe, uses the same TXT reader as the DLL |
| `packages/` | instructions and `script.xml` for the packages |

FLMM itself copies every DLL of a mod to `EXE` and adds it to `[Resources]`. Two details of the FLMM package
come from testing with FLMM 1.31:

- The DLL is in the mod's main folder. Inside the mod's `EXE` folder, FLMM skipped the entry when the mod was activated again.
- `script.xml` appends a comment to `freelancer.ini`. Without it, the entry stayed behind if FLMM had been
  restarted before the mod was deactivated.

```sh
./build.sh       # MinGW-w64, creates TextForge.dll and TextPacker.exe in release/EXE
./package.sh     # builds the downloads into dist/, takes the version as argument
tests/run.sh     # TXT reader natively, then the DLL and TextPacker under Wine
```

With Visual Studio: `cmake -S . -B build -A Win32 && cmake --build build --config Release`.

## License

[MIT](LICENSE)
