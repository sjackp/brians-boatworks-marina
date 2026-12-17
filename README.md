# Brian's Boatworks & Marina

Version 1.0.3 unlocks Brian's Marina as a working marina for your boats.

Register, repair, customize, store, sell and request your boats through the marina and phone.

## Requirements

Windows x64, GTA VI Xbox 1.0.2.1 (build 1794606036) running through standard Vodka. Requires ViceHook 0.3.2 or newer. Both downloads include VISE 0.6.0, NMVI build patch 1794606036.1 and an optional official ViceHook 0.14.0 runtime.

On ViceHook 0.14.0 with Xbox build 1794606036, a live run verified startup, the Marina shop and phone app, keyboard navigation, and recalling and storing a boat. Live checks remain open for ViceHook 0.3.2 and 0.13.0, buying and selling, and a second launch.

## Install with the guided installer

1. Close the game and Vodka.
2. Download the **installer ZIP** from the [1.0.3 release](https://github.com/sjackp/brians-boatworks-marina/releases/tag/v1.0.3) and extract the whole ZIP to a folder.
3. Open `Install-Marina.cmd` and select the standard Vodka folder containing `vodka.exe`.
4. Review the files marked **ADD** or **BACK UP AND REPLACE**, then type **YES** if you want to proceed. The installer keeps any existing ViceHook DLL, including self-compiled or unidentified builds. If the runner root has a different xinput1_4.dll, the installer explains the loader conflict and asks separately before replacing it.
5. Launch Vodka normally. To undo the install, close Vodka and run `Undo-Marina.cmd` from the same extracted folder. Undo restores verified originals from `Marina-Backups` and removes files the installer added. It stops if a file has changed since installation.

The two `.cmd` files start the bundled PowerShell script for install or undo. The installer uses local files from the ZIP and runs under your current Windows account. You can inspect the [command launcher](https://github.com/sjackp/brians-boatworks-marina/blob/main/installer/Install-Marina.cmd) and [PowerShell source](https://github.com/sjackp/brians-boatworks-marina/blob/main/installer/Install-Marina.ps1) before running them, or follow the copy-only steps below.

Use a separate standard Vodka installation if you normally use AmericasLauncher. The guided installer stops on a launcher-managed runner. If you installed an older version through the legacy installers, run the matching Marina uninstaller first, then the original NMVI uninstaller.

## Manual install without running any scripts

Use `Brians-Boatworks-and-Marina-v1.0.3.zip`. Close Vodka and the game, extract the ZIP to a separate folder, and locate the runner folder containing `vodka.exe`.

1. If VISE 0.6.0 is missing, copy the contents of `dependencies/VISE-0.6.0` into the runner. Keep any existing `vise.ini`. If the runner already has a different `xinput1_4.dll`, it may be the ViceHook standalone loader. VISE needs its own DLL of that name. Back up the existing DLL and replace it only if you choose to switch to VISE. Use a separate runner if you need to keep the current loader active.
2. Keep your existing ViceHook DLL. Only if there is no ViceHook DLL in the runner, copy `optional/ViceHook-0.14.0/ViceHook.dll` into `mods`. The license and notice travel with the optional runtime. Use VISE's root loader.
3. Copy `mods`, `plugins`, `scripts`, `NativeUIVI-probe`, `licenses` and `vise-vfs.ini` into the runner. Back up matching files before replacing them. Keep your settings if you customized `vise-vfs.ini` and check that its streaming paths match this release.
4. Launch Vodka normally. For a manual rollback, restore the files you backed up and remove the files you added.

## Recover from a ViceHook downgrade

If the Marina 1.0.2 installer downgraded ViceHook, install Marina 1.0.3 first, then reinstall your preferred ViceHook version using its runtime-only instructions for VISE. Marina 1.0.3 keeps an existing 0.3.2 DLL, so it will not upgrade it by itself.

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

## Credits

VISE by letilav0 and ViceHook by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. See `licenses/Brians-Boatworks`. This is an independent mod with no affiliation with Rockstar Games.
