# Brian's Boatworks & Marina

*Mods that feel like they belong.*

Register, repair, customize, store, sell and request your boats through the marina and phone. Version 1.0.0 uses BuckMe for sale payments and removes the duplicate sale amount notification.

## Requirements

Windows x64, Windows PowerShell 5.1, GTA VI Xbox 1.0.2.1 (1794606036) running through Vodka, VISE 0.6.0 and ViceHook 0.3.2. The installer checks the tested dependencies and specific entries in your original `data.rpf`. Other builds are unsupported.

## Install

1. Close the game. Install [NMVI — Native Menus VI](https://github.com/sjackp/nmvi) first, including its VISE and ViceHook prerequisites.
2. Extract `Brians-Boatworks-and-Marina-v1.0.0.zip` to a separate folder. Run `Install.cmd` as your normal Windows user.
3. If prompted, select the Vodka folder containing `vodka.exe` and the game folder containing `data.rpf`. Wait for the success message, then launch normally.

The installer reads your archive and builds loose UI files locally. Keep the ZIP for removal. No Python or archive replacement is required.

## Check, update or remove

From PowerShell in the extracted folder, run `.\Install.cmd -Check` for a read-only check. To choose folders explicitly, append `-Runner "D:\Vodka" -GameDir "D:\GTA VI"` with your own folders. To update, rerun the new installer. To remove, close the game and run `.\Install.cmd -Uninstall` from the matching package.

The installer keeps original files under `NMVI-installed` in the runner. It restores backups when removing unchanged files and leaves later edits alone. Keep that folder private.

## Compatibility

Visit the marina on foot to inspect a boat. Check the quoted price before confirming. Use the phone to request a registered boat. The installer uses `brianmarina.asi`, backs up and removes the previous plugin filename, and keeps the existing storage location `%LOCALAPPDATA%\PersonalVessel` for compatibility. Back up that folder and your save before testing. Uninstalling leaves your fleet, customization and in-game transactions intact.

## Credits

VISE by letilav0 and ViceHook by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. See `licenses` for notices. This is an independent mod with no affiliation with Rockstar Games.

The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors.
