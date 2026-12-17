"""Package the drop-in release from the local build outputs."""
import hashlib
from io import BytesIO
import json
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parent
archive = root / "dist" / "Brians-Boatworks-and-Marina-v1.0.3.zip"
optional_runtime = "optional/ViceHook-0.14.0"
runtime_dll_sha256 = "db1dd0e7248a0ffa6cf22029a7b07bd73363ca6309f4d92b6ab5569efecaf8bc"
files = {
    "Brians-Boatworks-README.md": root / "README.md",
    "mods/brianmarina.asi": root / "build/brianmarina.asi",
    "scripts/nmvi_app_personal_vessel.png": root / "installer/files/scripts/nmvi_app_personal_vessel.png",
    "NativeUIVI-probe/stream/clients/marina/client.ini": root / "drop-in/client.ini",
    "NativeUIVI-probe/stream/clients/marina/recipe.txt": root / "drop-in/recipe.txt",
    "licenses/Brians-Boatworks/LICENSE.txt": root / "LICENSE",
}
for license_file in (root / "licenses").iterdir():
    files[f"licenses/Brians-Boatworks/{license_file.name}"] = license_file

def pinned(path, digest):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Unexpected dependency hash: {Path(path).name}")
    return data


def write_zip(target, payload):
    target.parent.mkdir(exist_ok=True)
    with ZipFile(target, "w", ZIP_DEFLATED, compresslevel=9) as package:
        for name, content in sorted(payload.items()):
            entry = ZipInfo(name, (2026, 12, 17, 0, 0, 0))
            entry.compress_type = ZIP_DEFLATED
            entry.external_attr = 0o644 << 16
            package.writestr(entry, content)
    with ZipFile(target) as package:
        if package.testzip() is not None:
            raise SystemExit(f"Invalid ZIP: {target}")
    print(f"{hashlib.sha256(target.read_bytes()).hexdigest()}  {target.name}")


def installer_payload(payload, vise_files):
    install = {name: data for name, data in payload.items() if name.startswith((
        "mods/", "plugins/", "scripts/", "NativeUIVI-probe/", "licenses/"))
        or name == "vise-vfs.ini"}
    install["mods/ViceHook.dll"] = payload[f"{optional_runtime}/ViceHook.dll"]
    for name, data in payload.items():
        if name.startswith(f"{optional_runtime}/") and not name.endswith(".dll"):
            install["licenses/ViceHook-0.14.0/" + name.rsplit("/", 1)[1]] = data
    install.update(vise_files)
    manifest = {"files": [
        {"path": name, "sha256": hashlib.sha256(data).hexdigest()}
        for name, data in sorted(install.items())
    ]}
    result = {f"payload/{name}": data for name, data in install.items()}
    result["payload.json"] = (json.dumps(manifest, indent=2) + "\n").encode()
    for name in ("Install-Marina.cmd", "Undo-Marina.cmd", "Install-Marina.ps1", "INSTALLER-README.md"):
        result[name] = (root / "installer" / name).read_bytes()
    return result


if __name__ == "__main__":
    install_only = "--installer" in sys.argv[1:]
    args = [arg for arg in sys.argv[1:] if arg != "--installer"]
    if len(args) != 4:
        raise SystemExit("Usage: python Package.py <NMVI drop-in ZIP> <VISE 0.6.0 ZIP> <ViceHook 0.14.0 ZIP> <MinHook LICENSE.txt> [--installer]")
    nmvi = pinned(args[0], "5aff203771e18c0fff962382b1434dd37350e06224c0da7fab84ec5d33d39405")
    vise = pinned(args[1], "b4ca6e45c62f8eab523cbfc78bdc386831e7e908ee271f745964c14f002515ae")
    vicehook = pinned(args[2], "c49565a51da332bc838ce322700faa8c8259f4898b311d6ed2ce27e52a61a6f4")
    payload = {name: path.read_bytes() for name, path in files.items()}
    with ZipFile(BytesIO(nmvi)) as dependency:
        for entry in dependency.infolist():
            if entry.filename in payload:
                raise SystemExit(f"Duplicate package path: {entry.filename}")
            payload[entry.filename] = dependency.read(entry)
    with ZipFile(BytesIO(vise)) as runner:
        prefix = "VISE-Runner-Bundle-0.6.0-windows-x64/"
        vise_files = {
            name: runner.read(prefix + name)
            for name in ("xinput1_4.dll", "vise_core.dll", "vise.ini", "profiles/1.0.2.1.json",
                         "profiles/natives.1.0.2.1.json", "licenses/VISE.txt")
        }
    with ZipFile(BytesIO(vicehook)) as dependency:
        for source, name in (("bin/ViceHook.dll", "ViceHook.dll"),
                             ("LICENSE", "LICENSE.txt"), ("NOTICE.md", "NOTICE.md")):
            payload[f"{optional_runtime}/{name}"] = dependency.read(source)
    if hashlib.sha256(payload[f"{optional_runtime}/ViceHook.dll"]).hexdigest() != runtime_dll_sha256:
        raise SystemExit("ViceHook.dll does not match the published 0.14.0 manifest")
    payload[f"{optional_runtime}/MinHook-LICENSE.txt"] = Path(args[3]).read_bytes()
    payload[f"{optional_runtime}/NativeDB-LICENSE.txt"] = payload["licenses/NMVI/NativeDB-LICENSE.txt"]
    if install_only:
        write_zip(archive.with_name(archive.stem + "-installer.zip"), installer_payload(payload, vise_files))
    else:
        payload.update({f"dependencies/VISE-0.6.0/{name}": data for name, data in vise_files.items()})
        write_zip(archive, payload)
