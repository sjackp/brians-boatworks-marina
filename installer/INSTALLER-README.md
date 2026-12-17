# Brian's Boatworks & Marina 1.0.3 installer

1. Close the game and Vodka.
2. Extract the entire ZIP into a folder of its own.
3. Double-click **Install-Marina.cmd** and select the standard Vodka folder containing `vodka.exe`.
4. Review the list of new and replaced files. Type **YES** to install. If a different root `xinput1_4.dll` exists, the installer asks separately before replacing it. ViceHook’s standalone loader and VISE use the same filename, and VISE needs its own copy.
5. When the installer reports success, launch Vodka normally.

For GTA VI Xbox build 1.0.2.1 (1794606036). Use a separate standard Vodka setup if you normally use AmericasLauncher. The installer includes the VISE 0.6.0 loader and profiles, NMVI and Marina. ViceHook 0.3.2 or newer is required. The installer installs the official ViceHook 0.14.0 DLL and its notices only when ViceHook is absent. Existing ViceHook DLLs are kept even if their versions are unknown. Existing VISE configuration files are kept.

If the Marina 1.0.2 installer downgraded ViceHook, install Marina 1.0.3 first, then reinstall your preferred ViceHook version using its runtime-only instructions for VISE. Marina 1.0.3 keeps an existing 0.3.2 DLL, so it will not upgrade it by itself.

On ViceHook 0.14.0 with Xbox build 1794606036, a live run verified startup, the Marina shop and phone app, keyboard navigation, and recalling and storing a boat. Live checks remain open for ViceHook 0.3.2 and 0.13.0, buying and selling, and a second launch.

## Undo the install

Close Vodka, double-click **Undo-Marina.cmd**, select the same runner, and review and confirm the undo. The installer restores verified originals from `Marina-Backups` and removes files it added. If a file has changed since installation or a backup fails verification, undo stops before changing any files. Keep the extracted installer and backup folder if you want to undo later. Undo restores runner files only. Your saves and fleet files stay in place.

An earlier installer-based Marina or NMVI install must be removed with its matching uninstaller, Marina first, then NMVI.

For a read-only preview, run `Install-Marina.cmd -Runner "C:\path\to\Vodka" -Check` or `Undo-Marina.cmd -Runner "C:\path\to\Vodka" -Check` from a terminal.
