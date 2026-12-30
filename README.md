# Brian's Boatworks & Marina 2.1.0

## How to open the shop

**Double-tap Right to Inspect.** Stop at the boat lift at Brian's Marina, Brian's Boat Service or Perfecto Boatyard. Stay at the helm in free roam and put your phone away. When **Inspect** appears, press and release twice.

| Controller | Keyboard |
| --- | --- |
| **D-pad Right twice** | **Right Arrow twice** |

Inside the shop, use **A / Cross / Enter** to confirm. The double-tap opens the shop and costs nothing.

[**Windows 2.1.0**](https://github.com/sjackp/brians-boatworks-marina/releases/latest) · [**Linux 2.1.0 for PengVIn**](https://github.com/sjackp/brians-boatworks-marina/releases/tag/pengvin-v2.1.0) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/uFNfZY4MCX)

Own your boats and live on them. Sleep on board, keep your guns and stash bags there, and dock at three marinas. Register, repair, upgrade, paint, customize or sell your boats at the shop, and call them from your phone.

<!-- photos -->
![Jason on his phone and Lucia asleep on their boat at sunset](images/cover.jpg)
<!-- /photos -->

Works with GTA VI Xbox **1.0.2.1** on Windows. No ViceHook, VISE or NMVI needed.


## What's new in 2.1

Driving a registered boat should no longer cause short freezes. Marina now saves the position once in the background after the boat stops. On Windows, if you quit while driving, the last saved position may be behind you.

**Check the price as you browse.** The shop shows the base rate on a category and the price of the selected option inside it. On a $45,000 Rhode with the default settings, stickers cost $113, standard paint costs $900 and the fourth engine upgrade costs $11,250. Colors in the same finish can share a price.

- Set individual registration prices for all **46 boats and variants**. Selling pays 45% of the current registration price, rounded down.
- Choose rates for paint finishes, interior colors, liveries, lettering, lights, stickers, roofs, layouts and deck items. The roof price is for the next roof in the cycle.
- Set separate prices for **18 upgrade levels** across the engine, ECU, turbo, fuel system, exhaust, propeller and hull coating. Each level has its own full purchase price.
- Preview for free. **Owned** means currently fitted. Keeping it, removing an item or choosing Stock is free. Buying a previous upgrade again can cost money.
- Check service fees before you confirm. A wreck recovery includes delivery, so you pay once. A failed save after a payment may leave the charge in place. Back up your records before updating.

### Choose a pricing mode

| Mode | Registration | Shop and phone services |
| --- | --- | --- |
| **Immersive** (included INI) | Your boat prices | Configurable upgrades. Repair 5%, wreck recovery 10%, recall 1%, storage free by default. |
| **Classic** | Your boat prices | Wreck recovery 10%. Other services and customization are free. |
| **Free** | Free | All services and upgrades are free. Selling pays $0. |

Change `Mode` in `[Pricing]` and restart. With no settings file, the Windows build falls back to Classic. Use `PriceMultiplier=0.75` for a 25% discount on boats and fixed fees. Percentage fees use the adjusted boat value once and round up to whole dollars.

In Immersive, enter a percentage like `0.25%`, a flat amount like `250`, or `Free`. Leave the rest alone. To change just one boat, add a line under the existing `[Overrides]` heading. For example, `Azure.Engine.Level4=15000` changes only that upgrade. `Airboat09.Stickers=Free` makes stickers free on that boat. The included **Marina-Pricing-Guide.txt** explains option IDs and includes a prompt for anyone who prefers to edit the INI with an AI assistant.

### Change the Inspect button

Under `[Controls]`, leave `InspectButton=Default` for the double-tap above. You can try `A`, `B`, `X` or `Y` if the game maps that context action. `InspectKey=F6` adds a separate keyboard shortcut while Inspect is available. Use `None` to turn it off. These settings leave purchase confirmation unchanged.

### Windows drive fix

The shop and phone can now load when the game is installed on a drive letter the game reserves internally, including D:, G: and T:. Marina copies the menu files to local app data on those drives. Keep the INI beside the DLL. Startup handling also changed to improve compatibility with other native mods.

## Install

### Linux with PengVIn

Use **PengVIn 0.3.1 or later** on x86-64 Linux with game build **1.0.2.1**. VISE is optional.

1. Close the game and back up your Marina data folder. Download [the Linux ZIP](https://github.com/sjackp/brians-boatworks-marina/releases/tag/pengvin-v2.1.0).
2. Extract the `BriansMarina` folder into `~/.local/share/PengVIn/mods/`. Keep the folder name unchanged and enable the mod in PengVIn. If you use **Mods → Browse**, check the version before updating. The catalog updates separately from GitHub.
3. In Marina's settings, choose a pricing mode, price multiplier, Inspect button, keyboard shortcut and fees for repair, recovery, recall and storage. Restart the game to apply changes.
4. Choose **Use INI** for any setting you want the file to control. Marina creates `BriansMarina.ini` on first launch in `~/.local/share/PengVIn/mods/.pengvin/data/BriansMarina/`. Edit that copy for boat prices and individual overrides.

The ZIP's testing note predates two successful live Linux runs with Immersive and Free selected through PengVIn. Both runs included VISE, Kerosene and Brutal Overkill.

### Windows

**Windows** uses `Brians-Boatworks-and-Marina-v2.1.0.zip`.

1. Close the game and open your mods folder:
   - **Vodka:** turn on **Native mods**, then click **Open folder** next to **Mods folder**.
   - **larp-more-better and LarpCity:** open the `mods` folder next to the `bin` folder.
2. Unzip the download. Copy everything inside the ZIP’s `mods` folder into your mods folder. `BriansMarina.dll` and the `BriansMarina` folder need to sit side by side.
3. Start the game. Pull up to the boat lift at Brian’s Marina and **double-tap D-pad Right or Right Arrow** when Inspect appears.
4. Register your first boat at the lift. The Brian's Marina phone app lists your registered boats.

### Using VISE?

**VISE 0.7.1 or newer:** there’s nothing extra to copy. The phone icon is in the `BriansMarina` folder, so keep that folder next to `BriansMarina.dll`. You can ignore the ZIP’s `scripts` folder.

**VISE older than 0.7.1:** update VISE, or copy `nmvi_app_personal_vessel.png` from the ZIP’s `scripts` folder into VISE’s `scripts` folder. That’s the one next to `vise_core.dll`:

- **Vodka:** `scripts`, next to `vodka.exe`
- **larp-more-better and LarpCity:** `bin\scripts`, not the `scripts` folder next to `bin`

**No VISE?** You don’t need the `scripts` folder at all.

## Updating on Windows

**Before updating**, back up `%LOCALAPPDATA%\PersonalVessel` and any existing `BriansMarina.ini`. Install the new DLL and matching menu folder together. Copy the new INI beside the DLL and bring over your preferred prices. The old single Customization fee is now split into categories.

**From 1.2 or newer:** close the game and replace both `BriansMarina.dll` and the `BriansMarina` folder. Your boats stay.

**From 1.0.4 or older:** Back up `%LOCALAPPDATA%\PersonalVessel` first. If you used the old installer, run its `Undo-Marina.cmd`. If you installed by hand, move `mods/brianmarina.asi` and `NativeUIVI-probe/stream/clients/marina` out of the Vodka folder. If the old NMVI setup is still active, use a clean Vodka folder for this version.

## Uninstall on Windows

Close the game. Remove `BriansMarina.dll`, `BriansMarina.ini`, `Marina-Pricing-Guide.txt` and the `BriansMarina` folder from your mods folder. If you copied the phone icon into VISE’s `scripts` folder, remove it too. Leave `%LOCALAPPDATA%\PersonalVessel` in place to keep your boats.

## Earlier updates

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

- **Shops:** Brian’s Marina, Brian’s Boat Service and Perfecto Boatyard are marked on the map. Stop at the boat lift or one of the other shops in free roam, stay at the helm, and put your phone away. **Double-tap D-pad Right or Right Arrow to Inspect.**
- **Register or customize:** Use **Services** to register, repair, respray or change the livery. Repairing also fills the tank. Use **Performance** for upgrades. Other tabs show options for your boat. You can register up to five boats.
- **Sell:** Choose **Sell** in **Services** or pick a boat under **Stored Vehicles**. Check the price, then press Select again within eight seconds to confirm.
- **Sleep:** Go to the bed on your Rhode, Torlan, Sea Enchantress, Dibnah, Yakuruna or Shasa and use the prompt.
- **Loadout and stash bags:** Stand by the **Loadout** and **Storage** prompts on your boat. Work boats, kayaks and jet skis don't have them. Take your bags out before you sell or unregister a boat.
- **Dock a boat:** Stop at a dock near any of the three shops and get out. The boat is stored right there.
- **Request a boat:** Register a boat first. Then stand near clear water, open the **Brian’s Marina** app on your phone, choose a boat and select **Request**.
- **Store a boat:** Stop the boat and get out. Open the app, select the boat and choose **Return to Storage**.
- **Recover a wrecked boat:** Select it in the app and pay for the repair. Check the price on the phone. Recovery includes delivery.

| In the shop | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| **Open Inspect at the lift** | **Right twice** | **Right twice** | **Right Arrow twice** |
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
