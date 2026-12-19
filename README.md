# Brian's Boatworks & Marina

[**Download**](https://github.com/sjackp/brians-boatworks-marina/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/H2VmPuv2kh)

Version 0.3.0 unlocks Brian's Marina as a working marina for your boats.

Register, repair, customize, store, sell and request your boats through the marina and phone.

## Requirements

Windows x64, GTA VI Xbox **1.0.2.1** (build `1794606036`) and a Vodka runner with its built-in native DLL mod loader. No separate ViceHook, VISE or NMVI installation is required.

Enable only one of the standalone Home Sweet Home and Brian's Marina builds per game session. Both use the same game timer hook.

## Install

1. Close the game and Vodka. Back up your save and `%LOCALAPPDATA%\PersonalVessel`, which holds your fleet.
2. If upgrading from a guided install, run the matching old `Undo-Marina.cmd` before installing 0.3.0. For an older manual install, move `mods/brianmarina.asi` and `NativeUIVI-probe/stream/clients/marina` out of the runner. Use a clean Vodka profile if the old NMVI streaming provider is still active.
3. Extract the ZIP. Copy the contents of its `mods` folder into your Vodka `mods` folder. You should have `mods/BriansMarina.dll` and `mods/BriansMarina/` beside each other.
4. On a profile that already uses VISE for its UI, also copy the supplied `scripts/nmvi_app_personal_vessel.png` to the runner's `scripts` folder. Back up an existing copy before replacing it.
5. Launch Vodka normally and approach Brian's Marina by boat in free roam.

## Uninstall

Close the game and Vodka. Remove `mods/BriansMarina.dll` and the `mods/BriansMarina/` folder. If you installed the optional phone icon, remove it or restore the copy it replaced. You can also remove `mods/BriansMarina.log` and `mods/BriansMarina.log.previous`. Keep `%LOCALAPPDATA%\PersonalVessel` to retain your fleet for reinstalling.

## What happens at launch

The DLL assembles the marina screens from your local game using the included recipe. Check `mods/BriansMarina.log` if the menus fail to load.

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

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/H2VmPuv2kh) or [Fluxer](https://fluxer.gg/Z0qk4uIE) and start a post in **#feedback**. Use one post per bug or idea.

## Credits

Includes adapted VISE, ViceHook, NMVI and MinHook code. VISE is by letilav0 and ViceHook is by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. See `licenses/Brians-Boatworks`. This is an independent mod with no affiliation with Rockstar Games.
