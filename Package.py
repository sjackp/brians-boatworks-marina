"""Package the drop-in release from the local build outputs."""
import hashlib
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parent
archive = root / "dist" / "Brians-Boatworks-and-Marina-v1.0.0-drop-in.zip"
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

if __name__ == "__main__":
    payload = {name: path.read_bytes() for name, path in files.items()}
    archive.parent.mkdir(exist_ok=True)
    with ZipFile(archive, "w", ZIP_DEFLATED, compresslevel=9) as package:
        for name, content in sorted(payload.items()):
            entry = ZipInfo(name, (2026, 12, 17, 0, 0, 0))
            entry.compress_type = ZIP_DEFLATED
            entry.external_attr = 0o644 << 16
            package.writestr(entry, content)
    print(f"{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}")
