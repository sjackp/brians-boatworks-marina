# Brian's Boatworks & Marina

Unlocks Brian's Marina as a working marina for your boats.

Register, repair, customize, store, sell and request your boats through the marina and phone.

## Requirements

Windows x64, GTA VI Xbox 1.0.2.1 (build 1794606036) running through Vodka, VISE 0.6.0 and ViceHook 0.3.2. The Marina ZIP includes [NMVI drop-in for build 1794606036](https://github.com/sjackp/nmvi/releases/tag/build-1794606036).

## Install

Close the game and back up your game saves and marina fleet files. Copy the packages into the Vodka folder containing `vodka.exe` in this order.

1. VISE 0.6.0
2. ViceHook 0.3.2
3. The contents of `Brians-Boatworks-and-Marina-v1.0.1.zip` (Marina and NMVI)

Let the ZIP replace `plugins/vise-vfs.asi` and `vise-vfs.ini`. Back up those files first if you customized them. Launch normally.

**Upgrading from the old installer?** Run the original Marina uninstaller first, then the original NMVI uninstaller. After copying the ZIP, check that `brianmarina.asi` is the only Marina plugin in Vodka's `mods` folder. Keep your fleet files to carry over your boats and customization.

## What happens at launch

No Rockstar files are included. `recipe.txt` describes how to arrange menu parts that NMVI gets from your running game. The five shop pages and the phone page are built and checked on every launch. If one cannot be built, the marina menus stay off, the stock shop and phone keep working, and `vise.log` gives the reason on lines starting with `[nmvi]`.

## Open the marina shop

In free roam, drive a supported boat to the boat lift at Brian's Marina. Stop in the water by the docks, stay at the helm and put your phone away. Press the button shown on the **Inspect** prompt to open the shop.

| In the shop | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Move between rows or preview options | D-pad | D-pad | Arrow keys |
| Switch shop tabs | LB / RB | L1 / R1 | Page Up / Page Down |
| Select or keep a preview | A | Cross | Enter |
| Cancel a preview | B | Circle | Backspace |
| Exit the shop | Hold B for 3 seconds | Hold Circle for 3 seconds | Hold Backspace for 3 seconds |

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
