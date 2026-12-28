# Brian's Boatworks & Marina 2.0.2

[**Download**](https://github.com/sjackp/brians-boatworks-marina/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/uFNfZY4MCX)

On Linux with PengVIn? Get the PengVIn build from the [Releases page](https://github.com/sjackp/brians-boatworks-marina/releases/tag/pengvin-v2.0.1).

Own your boats and live on them. Sleep on board, keep your guns and stash bags there, and dock at three marinas. Register, repair, upgrade, paint, customize or sell your boats at the shop, and call them from your phone.

<!-- photos -->
![Jason on his phone and Lucia asleep on their boat at sunset](images/cover.jpg)
<!-- /photos -->

Works with GTA VI Xbox **1.0.2.1** on Windows. No ViceHook, VISE or NMVI needed.


## Install

1. Close the game and open your mods folder:
   - **Vodka:** turn on **Native mods**, then click **Open folder** next to **Mods folder**.
   - **larp-more-better and LarpCity:** open the `mods` folder next to the `bin` folder.
2. Unzip the download. Copy everything inside the ZIP’s `mods` folder into your mods folder. `BriansMarina.dll` and the `BriansMarina` folder need to sit side by side.
3. Start the game. Pull up to the boat lift at Brian’s Marina and use the **Inspect** prompt.
4. Register your first boat at the lift. The Brian's Marina phone app lists your registered boats.

### Using VISE?

**VISE 0.7.1 or newer:** there’s nothing extra to copy. The phone icon is in the `BriansMarina` folder, so keep that folder next to `BriansMarina.dll`. You can ignore the ZIP’s `scripts` folder.

**VISE older than 0.7.1:** update VISE, or copy `nmvi_app_personal_vessel.png` from the ZIP’s `scripts` folder into VISE’s `scripts` folder. That’s the one next to `vise_core.dll`:

- **Vodka:** `scripts`, next to `vodka.exe`
- **larp-more-better and LarpCity:** `bin\scripts`, not the `scripts` folder next to `bin`

**No VISE?** You don’t need the `scripts` folder at all.

## Updating from an older version?

**From 1.2 or newer:** close the game and replace both `BriansMarina.dll` and the `BriansMarina` folder. Your boats stay.

**From 1.0.4 or older:** Back up `%LOCALAPPDATA%\PersonalVessel` first. If you used the old installer, run its `Undo-Marina.cmd`. If you installed by hand, move `mods/brianmarina.asi` and `NativeUIVI-probe/stream/clients/marina` out of the Vodka folder. If the old NMVI setup is still active, use a clean Vodka folder for this version.

## Uninstall

Close the game. Remove `BriansMarina.dll` and the `BriansMarina` folder from your mods folder. If you copied the phone icon into VISE’s `scripts` folder, remove it too. Leave `%LOCALAPPDATA%\PersonalVessel` in place to keep your boats.

## What’s new

- 2.0.2: Marina now starts on larp-more-better 0.9.
- 2.0.1: Marina now loads when VISE or another mod starts before it.
- Sleep on six boats, with a rested wake-up and your phone in bed. Jason and Lucia can share the bed on the Rhode and the Torlan.
- Get your guns from the Loadout on 20 boats.
- Keep stash bags on the same 20 boats. They stay there after a restart.
- Your boats lie docked in the water. There are two new shops with docks: Brian's Boat Service and Perfecto Boatyard.
- Upgrade engine, turbo, propeller and more in the new Performance tab.
- 250 paint colors and 15 finishes.
- Read the [full changelog](CHANGELOG.md).
- Known issue: Homestead's icon can disappear while Marina is highlighted. It returns when Homestead is highlighted.

<!-- photos -->
| Live on board | Boats on your phone |
| --- | --- |
| ![Jason and Lucia on the Torlan](images/torlan.jpg) | ![The boat app on the phone](images/phone-app.jpg) |

| Services | Performance |
| --- | --- |
| ![The Services tab in the shop](images/services.jpg) | ![The Performance tab in the shop](images/performance.jpg) |

| Underwater lights | Boat names |
| --- | --- |
| ![A Torlan with green underwater lights](images/underwater-lights.jpg) | ![Picking a name for the hull](images/boat-names.jpg) |
<!-- /photos -->

## Use the marina

- **Shops:** Brian’s Marina, Brian’s Boat Service and Perfecto Boatyard are marked on the map. Stop at the boat lift or one of the other shops in free roam, stay at the helm, and put your phone away. Press **Inspect**.
- **Register or customize:** Use **Services** to register, repair, respray or change the livery. Repairing also fills the tank. Use **Performance** for upgrades. Other tabs show options for your boat. You can register up to five boats.
- **Sell:** Choose **Sell** in **Services** or pick a boat under **Stored Vehicles**. Check the price, then press Select again within eight seconds to confirm.
- **Sleep:** Go to the bed on your Rhode, Torlan, Sea Enchantress, Dibnah, Yakuruna or Shasa and use the prompt.
- **Loadout and stash bags:** Stand by the **Loadout** and **Storage** prompts on your boat. Work boats, kayaks and jet skis don't have them. Take your bags out before you sell or unregister a boat.
- **Dock a boat:** Stop at a dock near any of the three shops and get out. The boat is stored right there.
- **Request a boat:** Register a boat first. Then stand near clear water, open the **Brian’s Marina** app on your phone, choose a boat and select **Request**.
- **Store a boat:** Stop the boat and get out. Open the app, select the boat and choose **Return to Storage**.
- **Recover a wrecked boat:** Select it in the app and pay for the repair. It costs 10% of the boat’s price.

| In the shop | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Move between options | D-pad | D-pad | Arrow keys |
| Change tabs or paint groups | LB / RB | L1 / R1 | Q / Tab or Page Up / Page Down |
| Select or keep a change | A | Cross | Enter |
| Cancel a change | B | Circle | Esc or Backspace |
| Leave the shop | Hold B for 3 seconds | Hold Circle for 3 seconds | Hold Backspace for 3 seconds |

In the paint picker, first choose which part of the boat to paint. Then use Left/Right for the color and Up/Down for the finish. Use Up/Down for liveries.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/uFNfZY4MCX) or [Fluxer](https://fluxer.gg/YsZkVK3l) and start a post in **#feedback**. Use one post per bug or idea.

## Source code

The source isn't public. If you're a modder and want to use something from this mod, ask me on Discord (https://discord.gg/uFNfZY4MCX). I'm usually happy to help if you credit and link the mod.

## Credits

Includes adapted VISE, ViceHook, NMVI and MinHook code. VISE is by letilav0 and ViceHook is by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. Remembering stash bags uses code adapted from BikeStash by matstar862, with parts from Kerosene Stash Bag by Maxello1. Trunk sizes come from Real Garages VI by korpsicle. See `licenses/`. This is an independent mod with no affiliation with the makers of GTA VI.
