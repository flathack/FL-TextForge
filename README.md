# FL-TextResources

Namen (`ids_name`) und Infocards (`ids_info`) für Freelancer aus einer einfachen TXT-Datei,
statt Resource-DLLs mit Extra-Tools zu bearbeiten.

![Infocard aus der TXT-Datei](docs/infocard.png)

## Installation

`./package.sh` erzeugt in `dist/` zwei fertige Pakete, jeweils mit eigener Anleitung:

| Paket | Installation |
|---|---|
| `FL-TextResources-v1.0.0-Manual.zip` | `EXE` in den Freelancer-Ordner kopieren, eine Zeile in `freelancer.ini` ergänzen |
| `FL-TextResources-v1.0.0-FLMM.zip.flmod` | Mit dem Freelancer Mod Manager öffnen und aktivieren, der Eintrag entsteht automatisch |

Beim Kopieren gehört diese Zeile ans **Ende** von `[Resources]` in `EXE\freelancer.ini`:

```ini
DLL = TextResources.dll
```

Freelancer vergibt die Nummern nach der Reihenfolge der DLLs. Dazwischen eingefügt, verschiebt die
Zeile die Nummern aller folgenden DLLs.

Mit FLMM die TXT immer unter `mods\FL-TextResources\EXE\` bearbeiten und die Mod dafür
deaktivieren: Die Kopie im Spielordner ist schreibgeschützt und wird beim Deaktivieren gelöscht.

## Die TXT-Datei

```ini
; Kommentar (nur als eigene Zeile)

[names]
458753 = Adler Mk II
196766 = Planet Neu-Manhattan

[infocard 458755]
<center><b>Adler Mk II</b></center>

Jede Zeile wird ein Absatz.
<color=#FF8000>Nur für Piloten mit Lizenz.</color>
```

Die Nummer ist dieselbe wie in den INI-Dateien:

- **Vorhandene Nummer:** ersetzt den Originaltext, egal aus welcher DLL er kommt.
- **Neue Nummer:** legt einen Text an, z. B. `ids_name = 458753` in `shiparch.ini`.

Welche Nummern frei sind, steht nach dem Start in `EXE\TextResources.log`. Mit den sechs
Original-DLLs sind es 458753 bis 524287. Namen und Infocards haben getrennte Nummernräume,
trotzdem sollte man jede Nummer nur einmal vergeben: Das Spiel zeigt sonst bei Bedarf die eine statt der anderen an.

| In Infocards | Wirkung |
|---|---|
| `<b>` `<i>` `<u>` | fett, kursiv, unterstrichen, jeweils mit `</b>` usw. beenden |
| `<color=#RRGGBB>` … `</color>` | Textfarbe |
| `<center>` … `</center>`, `<right>` … `</right>` | Ausrichtung, gilt für ganze Zeilen |
| Text beginnt mit `<RDL>` oder `<?xml` | wird unverändert als Original-XML übernommen |

In Namen erzeugt `\n` einen Zeilenumbruch. Als Kodierung gehen UTF-8, UTF-16 und Windows-1252.

**Mehrere Dateien:** Zusätzlich werden alle `*.txt` aus dem Ordner `EXE\TextResources\` gelesen, alphabetisch.
Bei doppelten Nummern gilt die letzte.

**Eigener Name:** DLL und TXT dürfen umbenannt werden (`MeinMod.dll` + `MeinMod.txt`). Mehrere Mods
können so je eine eigene Kopie mit eigenem Nummernbereich verwenden.

**Fehler** in der TXT stehen mit Zeilennummer als `PROBLEM:` in der Log-Datei.

## Grenzen

- Für FLServer dieselben Dateien und dieselbe Zeile verwenden, sonst kennt der Server die neuen Namen nicht.
  Er nutzt dieselben Funktionen wie der Client, ein Lauf mit FLServer steht aber noch aus.
- Editoren wie FLAtlas und Server-Tools, die Resource-DLLs direkt lesen, sehen die Texte aus der TXT nicht.
- Ebenso Plugins, die Texte selbst über `LoadString` holen statt über die Funktionen des Spiels.
- Änderungen wirken erst nach einem Neustart.
- Freelancer-Nachbauten, die Resource-DLLs nur als Daten laden, führen die DLL nicht aus.

## Technik

Freelancer und FLServer holen jeden Text über `FindResourceExA`, `SizeofResource` und `LoadResource`.
Die DLL ersetzt beim Laden diese Importe der EXE und liefert eigene Daten für die Nummern aus der TXT.
Alles andere geht unverändert an Windows. Es gibt keine festen Speicheradressen und keine geänderten Spieldateien.

| Datei | Inhalt |
|---|---|
| `src/text_file.*` | TXT lesen, Infocard-XML erzeugen (ohne Windows, nativ testbar) |
| `src/resource_hook.*` | Importe umleiten, Texte ausliefern |
| `src/dllmain.cpp` | Dateien finden, Log schreiben |
| `packages/` | Anleitungen und `script.xml` der Pakete |

FLMM trägt jede DLL aus dem `EXE`-Ordner einer Mod selbst unter `[Resources]` ein. Im `script.xml` steht
der Eintrag deshalb nicht noch einmal, sonst wäre er doppelt (mit FLMM 1.31 geprüft).

```sh
./build.sh       # MinGW-w64, erzeugt release/EXE/TextResources.dll
./package.sh     # baut und packt beide Pakete nach dist/, Version als Argument
tests/run.sh     # Parser nativ, danach die DLL unter Wine
```

Mit Visual Studio: `cmake -S . -B build -A Win32 && cmake --build build --config Release` (noch nicht getestet).
