================================================================================
  FL-TextResources - names and infocards from a TXT file
  Version for Freelancer Mod Manager (FLMM)
================================================================================

INSTALLATION
--------------------------------------------------------------------------------
1. Close Freelancer.

2. Double-click the file ending in .zip.flmod and open it with Freelancer Mod
   Manager.

   If that does not work: remove ".flmod" from the end of the file name, extract
   the ZIP and copy the folder "FL-TextResources" into the "mods" folder of the
   Mod Manager. script.xml and EXE must be directly inside that folder.

3. Select "FL-TextResources" in the Mod Manager and click "Activate".
   This adds the entry to freelancer.ini automatically.

4. Start the game once.

Activate mods that have their own text DLLs first and FL-TextResources last.
Freelancer assigns the numbers in the order of the DLLs.


DOES IT WORK?
--------------------------------------------------------------------------------
After starting the game there is a file EXE\TextResources.log in the Freelancer
folder. It lists the numbers that are free for new texts.


EDITING THE TXT FILE
--------------------------------------------------------------------------------
Always edit the file in the Mod Manager's folder:

      mods\FL-TextResources\EXE\TextResources.txt

1. Click "Deactivate" in the Mod Manager.
2. Edit and save the file.
3. Click "Activate" again and start the game.

The file in the Freelancer folder is only a copy. The Mod Manager makes it
read-only and deletes it when the mod is deactivated.

To try it out, remove the semicolon at the start of the line ";1268 = IT WORKS".
The first button of the main menu then shows this text.

@TEXTS@

FINISHING YOUR MOD
--------------------------------------------------------------------------------
TextPacker.exe turns the TXT file into ordinary resource DLLs, so that you can
release your mod without TXT files. Download it from
https://github.com/flathack/FL-TextResources/releases, copy it to the EXE folder
of your Freelancer folder while this mod is activated and double-click it. It
writes the finished DLLs to the folder EXE\packed, your existing DLLs are not
changed and all numbers stay the same.

To release a new DLL as an FLMM mod, put it into the main folder of your mod, next
to script.xml. FLMM then adds it to freelancer.ini by itself. Also copy the <data>
entry from the script.xml of this mod, so that FLMM removes the line again.

You can also drag files onto TextPacker.exe:
- a TXT file: creates a new DLL
- a TXT file and a DLL together: adds the texts to a copy of that DLL


UNINSTALLING
--------------------------------------------------------------------------------
Click "Deactivate" in the Mod Manager. Only EXE\TextResources.log may be left
over, you can delete it.


LICENSE
--------------------------------------------------------------------------------
MIT License, Copyright (c) 2026 flathack
https://github.com/flathack/FL-TextResources
