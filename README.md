# Brian's Boatworks & Marina

Version 1.0.2 unlocks Brian's Marina as a working marina for your boats.

Register, repair, customize, store, sell and request your boats through the marina and phone.

## Requirements

Windows x64, GTA VI Xbox 1.0.2.1 (build 1794606036) running through Vodka, VISE 0.6.0 and ViceHook 0.3.2. The ZIP includes VISE 0.6.0, the ViceHook 0.3.2 runtime, and NMVI drop-in for build 1794606036.

## Install

Close the game and back up your game saves and marina fleet files. Copy the packages into the Vodka folder containing `vodka.exe` in this order.

1. Extract `dependencies/VISE-Runner-Bundle-0.6.0-windows-x64.zip` and follow its installation instructions for Vodka.
2. Copy `dependencies/ViceHook-0.3.2/ViceHook.dll` into Vodka's `mods` folder. Back up any current ViceHook DLL first. If other mods require a different ViceHook version, use a separate compatible Vodka installation for Marina.
3. Copy the ZIP's `mods`, `plugins`, `scripts`, `NativeUIVI-probe` and `vise-vfs.ini` into the same Vodka folder.

Let the ZIP replace `plugins/vise-vfs.asi` and `vise-vfs.ini`. Back up those files first if you customized them. Launch normally.

**Upgrading from the old installer?** Run the original Marina uninstaller first, then the original NMVI uninstaller. After copying the ZIP, check that `brianmarina.asi` is the only Marina plugin in Vodka's `mods` folder. Keep your fleet files to carry over your boats and customization.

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

Close the game. Remove `mods/brianmarina.asi` and `NativeUIVI-probe/stream/clients/marina` from Vodka. You can also remove the sailboat icon listed under `scripts` in the Marina ZIP. Keep your fleet files if you plan to reinstall. If no other mods use NMVI, see the removal steps in `NMVI-README.md`.

## Credits

VISE by letilav0 and ViceHook by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. See `licenses/Brians-Boatworks`. This is an independent mod with no affiliation with Rockstar Games.
