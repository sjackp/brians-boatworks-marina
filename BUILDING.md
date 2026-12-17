# Building the plugins

Use Zig 0.17.1, the ViceHook 0.3.2 SDK and a VISE source checkout at `e3be05ee3bf494edc08623b4a35f9392225013b2`. Pass the folder containing VISE's core and sdk directories and the SDK folder containing inc and lib.

```powershell
.\Build.ps1 -Vise ..\VISE -ViceHookSdk ..\ViceHook\SDK -NmviSdk ..\nmvi\sdk
```

Plugins appear in `build`. The player installer ships with a pinned manifest. Use the release ZIP for installation. The repository contains the installer source and transformation recipe, with no game files. The recipe needs no developer folders.

Run the offline sale checks from this directory.

```powershell
zig c++ -std=c++17 -O2 tests/Sale.cpp -o build/Sale.exe
.\build\Sale.exe
```

The compiler can generate a distinct build ID. Verify the compiled sections before changing any pinned digest.
