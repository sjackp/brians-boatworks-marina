# Building the plugins

Use Zig 0.17.1, the ViceHook 0.3.2 SDK and a VISE source checkout at `e3be05ee3bf494edc08623b4a35f9392225013b2`. Pass the folder containing VISE's core and sdk directories and the SDK folder containing inc and lib.

```powershell
.\Build.ps1 -Vise ..\VISE -ViceHookSdk ..\ViceHook\SDK -NmviSdk ..\nmvi\sdk
```

Plugins appear in `build`. Download [NMVI-Native-Menus-VI-1794606036.1-drop-in.zip](https://github.com/sjackp/nmvi/releases/tag/build-1794606036.1) and pass the pinned dependency archives and MinHook license to create the bundled ZIP under `dist`.

```powershell
python Package.py <NMVI-drop-in.zip> <VISE-0.6.0.zip> <ViceHook-0.14.0-windows-x64.zip> <MinHook-LICENSE.txt>
```

The drop-in package ships the client declaration, transformation recipe, phone icon and plugin. NMVI builds the five shop screens and phone screen at launch. Keep generated UI files out of release packages. Keep the optional runtime separate from the manual install layout.

Run the offline sale checks from this directory.

```powershell
zig c++ -std=c++17 -O2 tests/Sale.cpp -o build/Sale.exe
.\build\Sale.exe
```

The compiler can generate a distinct build ID. Verify the compiled sections before changing any pinned digest.

Pass `--installer` to the same package command to build a separate installer ZIP. The installer payload contains the pinned VISE loader and profiles, the official ViceHook 0.14.0 runtime for runners without a ViceHook DLL, and NMVI's VFS plugin and configuration. It excludes optional VISE plugins. Run Install-Marina.cmd from the extracted ZIP. The installer targets standard Vodka and keeps per-install backups under Marina-Backups.

Smoke test on a disposable standard Vodka runner with Xbox build 1794606036 before distributing. Check startup, the reported ViceHook version, the VFS recipe, the Marina shop and the phone app.
