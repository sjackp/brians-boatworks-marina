# Brian's Boatworks & Marina

[**Download**](https://github.com/sjackp/brians-boatworks-marina/releases/latest) · [Install](#install-with-the-guided-installer) · [Getting help](#getting-help) · [Discord](https://discord.gg/H2VmPuv2kh) · [Fluxer](https://fluxer.gg/Z0qk4uIE)

Version 1.0.4 unlocks Brian's Marina as a working marina for your boats.

Register, repair, customize, store, sell and request your boats through the marina and phone.

## Requirements

- Windows x64, standard Vodka and GTA VI Xbox 1.0.2.1 (build `1794606036`).
- [ViceHook 0.3.2 or newer](https://github.com/0x000NULL/vicehook/releases). The author tested 0.13.0 and 0.14.0 in game with keyboard and mouse. Marina also passed live tests on 0.14.2.
- [VISE 0.7.1, Windows x64 runner bundle](https://github.com/letilav0/VISE/releases/tag/v0.7.1) is recommended. The new provider passed only offline checks on VISE 0.6.0. Marina 1.0.4 and NMVI 0.2.0 were tested in game on VISE 0.7.1 with ViceHook 0.14.0 and 0.14.2.

Marina includes NMVI. Install VISE first, then ViceHook, then Marina. Copy ViceHook's `bin/ViceHook.dll` into `mods`. Keep VISE's `xinput1_4.dll` at the runner root. ViceHook 0.14.2 does not ship a standalone loader in its main ZIP. Its optional loader command can replace the VISE loader when given a separate loader and `-Replace`. In a VISE runner, copy only `bin/ViceHook.dll` to `mods` and skip ViceHook's `install.bat`.

## Install with the guided installer

1. Close Vodka and the game. Extract `Brians-Boatworks-and-Marina-v1.0.4-installer.zip` to its own folder.
2. Open `Install-Marina.cmd` and select the standard Vodka folder containing `vodka.exe`.
3. Review the dependency checks and the list of files to add or replace. Type **YES** to proceed. NMVI's replacement `plugins/vise-vfs.asi`, its `vise-vfs.ini` and any other replaced files are backed up under `Marina-Backups`.
4. Launch Vodka normally.

Use `Undo-Marina.cmd` from the installer ZIP that created the backup. For a 1.0.2 or 1.0.3 rollback, run its matching old undo before installing 1.0.4, then restore the required runtimes if needed. For legacy installations, use the original Marina uninstaller followed by the original NMVI uninstaller.

## Manual install

Install VISE and ViceHook as described above. Close Vodka and extract `Brians-Boatworks-and-Marina-v1.0.4.zip` to a separate folder. Back up matching files, especially `plugins/vise-vfs.asi` and `vise-vfs.ini`, then copy `mods`, `plugins`, `scripts`, `NativeUIVI-probe`, `licenses` and `vise-vfs.ini` into the runner. Launch Vodka normally.

Reinstall NMVI after updating VISE. A VISE update can restore its stock `plugins/vise-vfs.asi`. Both providers hook the same streaming functions, so keep one copy active. NMVI's replacement supports VISE 0.7.1's add-on `.ztyp` handling, including deferring MapTypesStore requests until companion assets are registered. Custom prop (`.ztyp`) loading remains untested in game.

## Recover from a ViceHook downgrade

If Marina 1.0.2 downgraded ViceHook, close Vodka, back up the DLL in `mods`, and reinstall your preferred [official ViceHook runtime](https://github.com/0x000NULL/vicehook/releases) there. Keep VISE's root loader and copy only `bin/ViceHook.dll` into `mods`. Skip ViceHook's `install.bat` in a VISE runner. If you intend to use the old Marina undo, run it before restoring ViceHook.

## What happens at launch

No Rockstar files are included. `recipe.txt` describes how to arrange menu parts that NMVI gets from your running game. The five shop pages and the phone page are built and checked on every launch. If one cannot be built, the marina menus stay off, the stock shop and phone keep working, and `vise.log` gives the reason on lines starting with `[nmvi]`.

## Open the marina shop

In free roam, drive a supported boat to the boat lift at Brian's Marina. Stop in the water by the docks, stay at the helm and put your phone away. Press the button shown on the **Inspect** prompt to open the shop.

| In the shop | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Move between rows or preview options | D-pad | D-pad | Arrow keys |
| Switch shop tabs or paint color groups | LB / RB | L1 / R1 | Q / Tab or Page Up / Page Down |
| Select or keep a preview | A | Cross | Enter |
| Cancel a preview | B | Circle | Esc or Backspace |
| Exit the shop | Hold B for 3 seconds | Hold Circle for 3 seconds | Hold Backspace for 3 seconds |

In the paint picker, use Up/Down for paint channels and Left/Right for swatches. Use Up/Down for liveries. Shift+Tab also goes to the previous shop tab or color group. The phone uses the game's native keyboard controls.

## Register, customize or sell a boat

- **Register.** In **Services**, highlight **Register** and read the price before you select it. Selecting **Register** charges the active character's BuckMe account and adds the boat to your fleet. There are five shared storage spaces.
- **Customize.** Inspect a registered boat. Use **Services** for repair, respray and livery. Use **Bodywork**, **Interior** and **Equipment** for options supported by that hull. Follow the on-screen prompts to browse options, select to keep a preview or tap Back to discard it. Kept changes are saved for recall.
- **Sell.** Choose **Sell** in **Services**, or choose an owned boat in the **Stored Vehicles** tab. Review the BuckMe payout, release Select and select again within eight seconds to confirm. Tap Back to cancel. If you sell the boat you're driving, exit the shop and step clear of the hull.

## Request or store a boat

1. Stand on shore near clear water and open the in-game phone. Select the **Brian's Marina** app with the sailboat icon.
2. Choose a boat from the stored list and select **Request**. Close the phone and wait for delivery.
3. To store a boat that's already out, stop it and step clear. In the app, select the boat from the active list and choose **Return to Storage**.

## Remove

For a guided install, use `Undo-Marina.cmd` as described above. For a manual install, close the game and remove `mods/brianmarina.asi` and `NativeUIVI-probe/stream/clients/marina` from Vodka. You can also remove the sailboat icon listed under `scripts` in the Marina ZIP. Keep your fleet files if you plan to reinstall. If no other mods use NMVI, see the removal steps in `NMVI-README.md`.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/H2VmPuv2kh) or [Fluxer](https://fluxer.gg/Z0qk4uIE) and start a post in **#feedback**. Use one post per bug or idea.

## Credits

VISE by letilav0 and ViceHook by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. See `licenses/Brians-Boatworks`. This is an independent mod with no affiliation with Rockstar Games.
