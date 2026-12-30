================================================================================
  FL-TextResources - Namen und Infocards aus einer TXT-Datei
  Version für den Freelancer Mod Manager (FLMM)
================================================================================

INSTALLATION
--------------------------------------------------------------------------------
1. Freelancer schließen.

2. Die Datei mit der Endung .zip.flmod doppelklicken und mit dem Freelancer Mod
   Manager öffnen.

   Falls das nicht klappt: das ".flmod" am Ende des Dateinamens entfernen, die
   ZIP entpacken und den Ordner "FL-TextResources" in den Ordner "mods" des Mod
   Managers kopieren. Dort liegen script.xml und EXE direkt nebeneinander.

3. Im Mod Manager "FL-TextResources" auswählen und auf "Activate" klicken.
   Der Eintrag in freelancer.ini wird dabei automatisch angelegt.

4. Das Spiel einmal starten.

Mods mit eigenen Text-DLLs zuerst aktivieren und FL-TextResources zuletzt.
Freelancer vergibt die Nummern nach der Reihenfolge der DLLs.


FUNKTIONIERT ES?
--------------------------------------------------------------------------------
Nach dem Start gibt es im Freelancer-Ordner die Datei EXE\TextResources.log.
Darin stehen die freien Nummern für neue Texte.


DIE TXT-DATEI BEARBEITEN
--------------------------------------------------------------------------------
Immer die Datei im Ordner des Mod Managers bearbeiten:

      mods\FL-TextResources\EXE\TextResources.txt

1. Im Mod Manager auf "Deactivate" klicken.
2. Die Datei bearbeiten und speichern.
3. Wieder auf "Activate" klicken und das Spiel starten.

Die Datei im Freelancer-Ordner ist nur eine Kopie. Der Mod Manager setzt sie auf
schreibgeschützt und löscht sie beim Deaktivieren.

Zum Ausprobieren bei der Zeile ";1268 = ES FUNKTIONIERT" das Semikolon am Anfang
entfernen. Der erste Knopf im Hauptmenü zeigt dann diesen Text.

@TEXTS@

DEINSTALLATION
--------------------------------------------------------------------------------
Im Mod Manager auf "Deactivate" klicken. Übrig bleiben kann nur die Datei
EXE\TextResources.log, sie darf gelöscht werden.
