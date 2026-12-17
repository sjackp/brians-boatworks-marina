# Changelog

## 1.0.3

Supports ViceHook 0.3.2 or newer. Marina uses the runtime pad-state API when available. The guided installer keeps existing ViceHook DLLs and prompts before replacing a conflicting root loader. The manual ZIP keeps the official 0.14.0 DLL in an optional folder. Bundles NMVI build patch 1794606036.1.

On ViceHook 0.14.0 with Xbox build 1794606036, a live run verified startup, the Marina shop and phone app, keyboard navigation, and recalling and storing a boat. Live checks remain open for ViceHook 0.3.2 and 0.13.0, buying and selling, and a second launch.

If the Marina 1.0.2 installer downgraded ViceHook, install Marina 1.0.3 first, then reinstall your preferred ViceHook version using its runtime-only instructions for VISE. Marina 1.0.3 keeps an existing 0.3.2 DLL, so it will not upgrade it by itself.

## 1.0.2

Adds Q/Tab navigation for shop tabs and paint color groups, Shift+Tab for previous, and Esc for preview cancellation. Includes the pinned VISE 0.6.0 bundle, ViceHook 0.3.2 runtime and NMVI drop-in.

## 1.0.1

Copy the release ZIP into Vodka and launch normally. Marina uses NMVI to generate its shop and phone screens at startup. The ZIP ships without generated Rockstar UI assets.

The duplicate registration warning and fallback notifications use the Brian's Marina name. Existing fleet and customization data use the same storage paths.

## 1.0.0

Register, repair, customize, store, sell and request your boats through the marina and phone. Version 1.0.0 uses BuckMe for sale payments and removes the duplicate sale amount notification.
