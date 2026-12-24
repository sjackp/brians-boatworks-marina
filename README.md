# Brian's Boatworks & Marina 1.2.4

[**Download**](https://github.com/sjackp/brians-boatworks-marina/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/uFNfZY4MCX)

Make Brian’s Marina your boat shop. Register, repair, paint, customize or sell your boats at the dock. Store them and call them back from your phone.

Works with GTA VI Xbox **1.0.2.1** on Windows. No ViceHook, VISE or NMVI needed.


## Install

1. Close the game and open your mods folder:
   - **Vodka:** turn on **Native mods**, then click **Open folder** next to **Mods folder**.
   - **larp-more-better and LarpCity:** open the `mods` folder next to the `bin` folder.
2. Unzip the download. Copy everything inside the ZIP’s `mods` folder into your mods folder. `BriansMarina.dll` and the `BriansMarina` folder need to sit side by side.
3. Start the game. Pull up to the boat lift at Brian’s Marina and use the **Inspect** prompt.
4. Register your first boat at the lift. **The Brian's Marina phone app stays blank until you have a registered boat.**

### Using VISE?

**VISE 0.7.1 or newer:** there’s nothing extra to copy. The phone icon is in the `BriansMarina` folder, so keep that folder next to `BriansMarina.dll`. You can ignore the ZIP’s `scripts` folder.

**VISE older than 0.7.1:** update VISE, or copy `nmvi_app_personal_vessel.png` from the ZIP’s `scripts` folder into VISE’s `scripts` folder. That’s the one next to `vise_core.dll`:

- **Vodka:** `scripts`, next to `vodka.exe`
- **larp-more-better and LarpCity:** `bin\scripts`, not the `scripts` folder next to `bin`

**No VISE?** You don’t need the `scripts` folder at all.

## Updating from an older version?

**From 1.2, 1.2.2 or 1.2.3:** close the game and replace `BriansMarina.dll`. Your boats stay.

**From 1.0.4 or older:** Back up `%LOCALAPPDATA%\PersonalVessel` first. If you used the old installer, run its `Undo-Marina.cmd`. If you installed by hand, move `mods/brianmarina.asi` and `NativeUIVI-probe/stream/clients/marina` out of the Vodka folder. If the old NMVI setup is still active, use a clean Vodka folder for this version.

## Uninstall

Close the game. Remove `BriansMarina.dll` and the `BriansMarina` folder from your mods folder. If you copied the phone icon into VISE’s `scripts` folder, remove it too. Leave `%LOCALAPPDATA%\PersonalVessel` in place to keep your boats.

## What’s new

- Compatibility fixes with my other mods and VISE.
- Fixed the marina's phone app missing on larp-more-better and LarpCity when VISE is installed.
- With VISE 0.7.1 or newer, you no longer need to copy the phone icon into a `scripts` folder.
- Fixed Gloves or Stash Bags going missing from the wardrobe when the marina is installed.
- Fixed the marina sometimes not starting when Gloves or Stash Bags start first.
- Tested on Vodka 0.9.0, larp-more-better 0.8.1 and LarpCity v1.4-rc.2, together with Glove Compartment 2.0.2 and Too Much Baggage 2.0.2, ViceHook 0.31.0 and VISE 0.9.8.
- Known issue: Homestead's icon can disappear while Marina is highlighted. It returns when Homestead is highlighted.

## Use the marina

- **Shop:** Stop at the boat lift in free roam, stay at the helm, and put your phone away. Press **Inspect**.
- **Register or customize:** Use **Services** to register, repair, respray or change the livery. Other tabs show options for your boat. You can register up to five boats.
- **Sell:** Choose **Sell** in **Services** or pick a boat under **Stored Vehicles**. Check the price, then press Select again within eight seconds to confirm.
- **Request a boat:** Register a boat first, or the phone app will be blank. Then stand near clear water, open the **Brian’s Marina** app on your phone, choose a boat and select **Request**.
- **Store a boat:** Stop the boat and get out. Open the app, select the boat and choose **Return to Storage**.

| In the shop | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Move between options | D-pad | D-pad | Arrow keys |
| Change tabs or paint groups | LB / RB | L1 / R1 | Q / Tab or Page Up / Page Down |
| Select or keep a change | A | Cross | Enter |
| Cancel a change | B | Circle | Esc or Backspace |
| Leave the shop | Hold B for 3 seconds | Hold Circle for 3 seconds | Hold Backspace for 3 seconds |

In the paint picker, use Up/Down to pick which part of the boat to paint and Left/Right to pick a color. Use Up/Down for liveries.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/uFNfZY4MCX) or [Fluxer](https://fluxer.gg/YsZkVK3l) and start a post in **#feedback**. Use one post per bug or idea.

## Source code

The source isn't public. If you're a modder and want to use something from this mod, ask me on Discord (https://discord.gg/uFNfZY4MCX). I'm usually happy to help if you credit and link the mod.

## Credits

Includes adapted VISE, ViceHook, NMVI and MinHook code. VISE is by letilav0 and ViceHook is by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. See `licenses/`. This is an independent mod with no affiliation with Rockstar Games.
