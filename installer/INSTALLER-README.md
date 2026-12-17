# Brian's Boatworks & Marina 1.0.2 installer

1. Close the game and Vodka.
2. Extract the entire ZIP into a folder of its own.
3. Double-click **Install-Marina.cmd** and select the standard Vodka folder containing `vodka.exe`.
4. Review the list of new and replaced files. The installer warns if it will replace your ViceHook with 0.3.2. Type **YES** to install.
5. When the installer reports success, launch Vodka normally.

For GTA VI Xbox build 1.0.2.1 (1794606036). Use a separate standard Vodka setup if you normally use AmericasLauncher. The installer includes the VISE 0.6.0 loader and profiles, ViceHook 0.3.2, NMVI, and the Marina mod.

## Undo the install

Close Vodka, double-click **Undo-Marina.cmd**, select the same runner, and review and confirm the undo. The installer restores verified originals from `Marina-Backups` and removes files it added. If a file has changed since installation or a backup fails verification, undo stops before changing any files. Keep the extracted installer and backup folder if you want to undo later. Undo restores runner files only. Your saves and fleet files stay in place.

An earlier installer-based Marina or NMVI install must be removed with its matching uninstaller, Marina first, then NMVI.

For a read-only preview, run `Install-Marina.cmd -Runner "C:\path\to\Vodka" -Check` or `Undo-Marina.cmd -Runner "C:\path\to\Vodka" -Check` from a terminal.
