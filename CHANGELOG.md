# Changelog

## 2.1.0

- **Double-tap D-pad Right or Right Arrow to Inspect** at the lift. Choose a different context button or add a keyboard shortcut in the INI.
- Added Immersive, Classic and Free modes, 46 boat prices, fractional percentages, flat fees, a global multiplier and per-boat overrides.
- Added live quotes, an Owned label, separate appearance and equipment fees, and 18 upgrade prices across seven systems. Browsing, removal and stock options are free.
- Added separate repair, wreck recovery, recall and storage fees. Recovery includes delivery.
- Added a configuration guide with an optional AI editing prompt.
- Driving a registered boat should no longer cause short freezes. Its position is now saved when the boat stops, not while you drive.
- Windows now handles reserved drive letters and improves startup compatibility with other native mods.

**Linux:** The current download is [Marina 2.0.1 for PengVIn](https://github.com/sjackp/brians-boatworks-marina/releases/tag/pengvin-v2.0.1). Please use this link instead of the one inside the Windows ZIP.

## 2.0.2

**Fixes**

- Fixed Marina not starting on larp-more-better 0.9.
- The Inspect and Pay prompts now stay up when a small boat rocks on the waves.
- If a delivery can't be confirmed, the boat stays in your list and you can't be charged for it twice.
- Returning a boat to storage now waits until the game has let go of it. This should stop a crash.
- Boat gear is checked again at the end of a delivery and put back if it's missing.

**Good to know**

- If you're at the helm by the hoist and don't see Inspect, press right on the D-pad or the right arrow key once.

**Updating**

- Close the game and replace both `BriansMarina.dll` and the `BriansMarina` folder. Your boats stay.

## 2.0.1

**Fixes**

- Fixed Marina not loading when VISE or another mod starts before it.
- Fixed the phone app and boat shop missing when Marina starts later than usual.

**Updating**

- Close the game and replace both `BriansMarina.dll` and the `BriansMarina` folder. Your boats stay.

## 2.0

**Living on your boat**

- Sleep on the Rhode, Torlan, Sea Enchantress, Dibnah, Yakuruna and Shasa. You wake up rested, and you can use your phone in bed.
- Jason and Lucia can share the bed on the Rhode and the Torlan.
- Loadout: get your guns from your own boat, at the game's own Loadout prompt. Works on 20 boats.
- Stash bags: stow and take bags on the same 20 boats, at the game's own Storage prompt.
- Room for ten bags on the Marquis, Nepa, Torlan, Sea Enchantress, Dibnah, Yakuruna and Shasa. The other boats hold four.
- Bags stay in the boat when it's put away, when you load a save and when you restart the game.
- A boat with bags in it gets the game's own bag badge on the map.
- Take your bags out before you sell or unregister a boat. The shop reminds you.
- The game now counts your registered boats as yours.

**Docks**

- Your registered boats now lie in the water at Brian's Marina.
- Stop your boat at a dock and get out, and it's stored right there. It's still there after a restart.
- Two new shops with docks: Brian's Boat Service and Perfecto Boatyard.

**Performance**

- New Performance tab: Engine, ECU Tune, Turbo, Fuel System, Exhaust, Propeller and Hull Coating.
- The boat card shows Speed, Acceleration, Hull and Fuel, and what each upgrade changes.
- Go back to Stock at any time.

**Paint and looks**

- All 250 of the game's paint colors, up from 61. Seats, floor and trim get them too.
- 15 paint finishes, including matte, satin, brushed metal, chrome and glitter.
- Respray now names the part you're painting.
- Pick the name on your boat's hull from 184 of the game's own boat names.
- Pick the home port on the six boats that show one.
- Underwater lights and stickers on the boats that have them.
- Every livery can be picked, with its real name.

**Map and phone**

- Stored boats show on the map and minimap. Your boat icons are always blue.
- The shops have their own colored icons.
- Set Destination in the app marks the way to a boat.
- The app shows which dock each boat is at.
- The Request button shows a boat instead of a car.
- New phone app icon.

**Repairs and recovery**

- Repairing a boat also fills its tank.
- A wrecked or beached boat can be recovered from the app for 10% of its price. You see the price before you pay.

**Fixes**

- L1 and R1 should now change shop tabs on a DualSense over Bluetooth.
- The Inspect prompt no longer needs a tap before it shows.
- Notifications are shorter.

**Updating**

- From 1.2 or newer, close the game and replace both `BriansMarina.dll` and the `BriansMarina` folder. Your boats stay.

**Credits**

- Remembering stash bags uses code adapted from BikeStash by matstar862, with parts from Kerosene Stash Bag by Maxello1. Trunk sizes come from Real Garages VI by korpsicle. All are under the MIT license. See `licenses/`.

## 1.2.5

- Fixed the game crashing or freezing when you requested a boat while another boat of the same model was nearby.
- Fixed the "Sell for" banner staying on screen after you sold a boat or canceled the sale.
- The phone app now shows a "No boats yet" message when you haven't registered a boat. It used to be blank.
- The marina's icon on the big map now says "Brian's Marina" instead of "Safehouse".
- Tested on Vodka 0.9.0, larp-more-better 0.8.1 and LarpCity v1.4-rc.2.
- To update from 1.2 or newer, close the game and replace both `BriansMarina.dll` and the `BriansMarina` folder. Your boats stay.

## 1.2.4

- Compatibility fixes with my other mods and VISE.
- Fixed the marina's phone app missing on larp-more-better and LarpCity when VISE is installed.
- With VISE 0.7.1 or newer, you no longer need to copy the phone icon into a `scripts` folder.
- Fixed Gloves or Stash Bags going missing from the wardrobe when the marina is installed.
- Fixed the marina sometimes not starting when Gloves or Stash Bags start first.
- Tested on Vodka 0.9.0, larp-more-better 0.8.1 and LarpCity v1.4-rc.2, together with Glove Compartment 2.0.2 and Too Much Baggage 2.0.2, ViceHook 0.31.0 and VISE 0.9.8.
- To update from 1.2, 1.2.2 or 1.2.3, close the game and replace `BriansMarina.dll`. Your boats stay. If you use Glove Compartment or Too Much Baggage, update them to 2.0.2 too.

## 1.2.3

- Fixed the marina's map icon, shop and phone app not appearing on larp-more-better.
- Tested on Vodka 0.9.0, larp-more-better 0.8.1 and LarpCity v1.4-rc.2, together with my other mods.
- To update from 1.2 or 1.2.2, close the game and replace `BriansMarina.dll`. Your boats stay.

## 1.2.2

- Updated Marina's phone initialization so its app can appear alongside Homestead's. Both apps opened in testing with Homestead 0.2.0-rc.23 on Vodka.
- Known issue: Homestead's icon can disappear while Marina is highlighted. It returns when Homestead is highlighted.

## 1.2

- Turn on **Native mods** in Vodka to use the marina. No ViceHook, VISE or NMVI needed.
- Your boats carry over from the previous version.
- The respray camera now checks for walls and other obstructions.

## 1.0.4

Players install ViceHook and VISE separately. Marina bundles NMVI 0.2.0 with VISE 0.7.1 add-on `.ztyp` handling. The guided installer checks dependencies and detects a conflicting standalone loader before making changes. NMVI's provider and configuration replacements are backed up for undo.

The author reported that Marina, NMVI, Glove Compartment and Too Much Baggage worked in game on ViceHook 0.13.0 and 0.14.0 with keyboard and mouse. VISE 0.7.1 is recommended. The new provider passed only offline checks on VISE 0.6.0. Marina and NMVI passed in-game tests on VISE 0.7.1 with ViceHook 0.14.0 and 0.14.2. Custom prop (`.ztyp`) loading remains untested in game. The installer recognizes official ViceHook 0.14.2, which passed offline import and installer checks.

## 1.0.3

Supports ViceHook 0.3.2 or newer. Marina uses the runtime pad-state API when available. The guided installer keeps existing ViceHook DLLs and prompts before replacing a conflicting root loader. The manual ZIP keeps the official 0.14.0 DLL in an optional folder. Bundles NMVI 0.1.1 (tag `build-1794606036.1`).

On ViceHook 0.14.0 with Xbox build 1794606036, a live run verified startup, the Marina shop and phone app, keyboard navigation, and recalling and storing a boat. Live checks remain open for ViceHook 0.3.2 and 0.13.0, buying and selling, and a second launch.

If the Marina 1.0.2 installer downgraded ViceHook, install Marina 1.0.3 first, then reinstall your preferred ViceHook version using its runtime-only instructions for VISE. Marina 1.0.3 keeps an existing 0.3.2 DLL, so it will not upgrade it by itself.

## 1.0.2

Adds Q/Tab navigation for shop tabs and paint color groups, Shift+Tab for previous, and Esc for preview cancellation. Includes the pinned VISE 0.6.0 bundle, ViceHook 0.3.2 runtime and NMVI drop-in.

## 1.0.1

Copy the release ZIP into Vodka and launch normally. Marina uses NMVI to generate its shop and phone screens at startup. The ZIP ships without generated copies of the game's UI assets.

The duplicate registration warning and fallback notifications use the Brian's Marina name. Existing fleet and customization data use the same storage paths.

## 1.0.0

Register, repair, customize, store, sell and request your boats through the marina and phone. Version 1.0.0 uses BuckMe for sale payments and removes the duplicate sale amount notification.
