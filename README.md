# Brian's Boatworks & Marina

Unlocks Brian's Marina as a working marina for your boats.

Register, repair, customize, store, sell and request your boats through the marina and phone.

## Requirements

Windows x64, GTA VI Xbox 1.0.2.1 (build 1794606036) running through Vodka, VISE 0.6.0, ViceHook 0.3.2 and the **drop-in version of NMVI**. The older installer version of NMVI cannot build these menus.

## Install

Close the game and back up your save and `%LOCALAPPDATA%\PersonalVessel`. Copy into the Vodka folder (the one with `vodka.exe`) in this order:

1. VISE 0.6.0
2. ViceHook 0.3.2
3. [NMVI drop-in for build 1794606036](https://github.com/sjackp/nmvi/releases/tag/build-1794606036)
4. The contents of `Brians-Boatworks-and-Marina-v1.0.1.zip`

Launch normally. There is no installer.

**Coming from an older version?** If you used the installer, close the game and run its `Install.cmd -Uninstall` first: Marina, then NMVI. Delete `mods/PersonalVessel.asi` if it is still there. Two copies of the mod will not work together. Your fleet is kept.

## What happens at launch

No Rockstar files are included. `recipe.txt` describes how to arrange menu parts that NMVI gets from your running game. The five shop pages and the phone page are built and checked on every launch. If one cannot be built, the marina menus stay off, the stock shop and phone keep working, and `vise.log` gives the reason on lines starting with `[nmvi]`.

## Using it

Visit the marina on foot to inspect a boat. Check the quoted price before confirming. Use the phone to request a registered boat.

## Remove

Close the game. Delete `mods/brianmarina.asi`, `scripts/nmvi_app_personal_vessel.png`, `NativeUIVI-probe/stream/clients/marina` and `NativeUIVI-probe/stream/phone/personal_vessel`. Your fleet, customization and in-game transactions stay as they are.

## Credits

VISE by letilav0 and ViceHook by Ethan Aldrich. Native declarations are based on the ScriptHook VI NativeDB. The BuckMe wallet integration adapts work by ACDevkit and the Kerosene contributors. See `licenses/Brians-Boatworks`. This is an independent mod with no affiliation with Rockstar Games.
