================================================================================
  FL-TextResources - names and infocards from a TXT file
  Manual version (copy and paste)
================================================================================

INSTALLATION
--------------------------------------------------------------------------------
1. Close Freelancer.

2. Copy the "EXE" folder from this package into your Freelancer folder and
   confirm merging the folders. The Freelancer folder is the one that already
   contains "DATA" and "EXE". You then have:

      EXE\TextResources.dll
      EXE\TextResources.txt
      EXE\TextPacker.exe      (only needed to finish a mod, see below)

3. Back up EXE\freelancer.ini (just make a copy), then open it in a text
   editor. Find the [Resources] section and add this as its LAST DLL line:

      DLL = TextResources.dll

   In unmodified Freelancer it then looks like this:

      [Resources]
      DLL = InfoCards.dll
      DLL = MiscText.dll
      DLL = NameResources.dll
      DLL = EquipResources.dll
      DLL = OfferBribeResources.dll
      DLL = MiscTextInfo2.dll
      DLL = TextResources.dll

   If a mod has added more DLLs, leave them as they are. The new line always
   goes at the very end, otherwise the numbers of the other DLLs shift.

4. Save the file and start the game once.

Step 3 is needed only once. This package deliberately contains no freelancer.ini,
because it would overwrite the entries of other mods.


DOES IT WORK?
--------------------------------------------------------------------------------
After starting the game there is a file EXE\TextResources.log. It lists the
numbers that are free for new texts.

To try it out, find this line in EXE\TextResources.txt:

      ;1268 = IT WORKS

Remove the semicolon at the start, save and restart the game. The first button
of the main menu then shows this text.

@TEXTS@

FINISHING YOUR MOD
--------------------------------------------------------------------------------
TextPacker.exe turns the TXT file into ordinary resource DLLs, so that you can
release your mod without TXT files. Close the game, open the EXE folder and
double-click it. It writes the finished DLLs to the folder EXE\packed, your
existing DLLs are not changed and all numbers stay the same.

You can also drag files onto TextPacker.exe:
- a TXT file: creates a new DLL
- a TXT file and a DLL together: adds the texts to a copy of that DLL


UNINSTALLING
--------------------------------------------------------------------------------
First change back any INI files that use numbers from the TXT file. Then remove
the line "DLL = TextResources.dll" from freelancer.ini and delete
TextResources.dll, .txt and .log and TextPacker.exe from the EXE folder.


LICENSE
--------------------------------------------------------------------------------
MIT License, Copyright (c) 2026 flathack
https://github.com/flathack/FL-TextResources
