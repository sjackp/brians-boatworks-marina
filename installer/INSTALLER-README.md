# Brian's Boatworks & Marina 1.0.4 installer

## Requirements

- Windows x64, standard Vodka and GTA VI Xbox 1.0.2.1 (build `1794606036`).
- [ViceHook 0.3.2 or newer](https://github.com/0x000NULL/vicehook/releases). The author tested 0.13.0 and 0.14.0 in game with keyboard and mouse. Marina also passed live tests on 0.14.2.
- [VISE 0.7.1, Windows x64 runner bundle](https://github.com/letilav0/VISE/releases/tag/v0.7.1) is recommended. The new provider passed only offline checks on VISE 0.6.0. Marina 1.0.4 and NMVI 0.2.0 were tested in game on VISE 0.7.1 with ViceHook 0.14.0 and 0.14.2.

Install VISE first, then ViceHook, then Marina. Copy ViceHook's `bin/ViceHook.dll` into `mods`. Keep VISE's `xinput1_4.dll` at the runner root. ViceHook 0.14.2 does not ship a standalone loader in its main ZIP. Its optional loader command can replace the VISE loader when given a separate loader and `-Replace`. In a VISE runner, copy only `bin/ViceHook.dll` to `mods` and skip ViceHook's `install.bat`.

Close Vodka and the game, extract the whole installer ZIP, then open **Install-Marina.cmd** and select the folder containing `vodka.exe`. Review the plan and type **YES**. Missing or unsupported dependencies stop installation before any files change. Unknown ViceHook DLLs generate a warning and are kept. If the loader conflicts, restore VISE's copy before retrying.

Marina includes NMVI. The installer lists and backs up the original `plugins/vise-vfs.asi` and `vise-vfs.ini` before replacing them. Reinstall NMVI after updating VISE. A VISE update can restore its stock `plugins/vise-vfs.asi`. Both providers hook the same streaming functions, so keep one copy active. NMVI's replacement supports VISE 0.7.1's add-on `.ztyp` handling, including deferring MapTypesStore requests until companion assets are registered. Custom prop (`.ztyp`) loading remains untested in game.

## Undo

Close Vodka and the game. Undo restores verified originals from `Marina-Backups` and removes files the installer added. If an installed file has since changed, undo stops before writing. Use `Undo-Marina.cmd` from the installer ZIP that created the backup. For a 1.0.2 or 1.0.3 rollback, run its matching old undo before installing 1.0.4, then restore the required runtimes if needed. For legacy installations, use the original Marina uninstaller followed by the original NMVI uninstaller.

Run either command with `-Runner <Vodka folder> -Check` for a read-only preview.

## Recover from a ViceHook downgrade

If Marina 1.0.2 downgraded ViceHook, close Vodka, back up the DLL in `mods`, and reinstall your preferred [official ViceHook runtime](https://github.com/0x000NULL/vicehook/releases) there. Keep VISE's root loader and copy only `bin/ViceHook.dll` into `mods`. Skip ViceHook's `install.bat` in a VISE runner. If you intend to use the old Marina undo, run it before restoring ViceHook.
