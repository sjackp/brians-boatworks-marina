"""Package the drop-in release from the local build outputs."""
import hashlib
from io import BytesIO
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parent
archive = root / "dist" / "Brians-Boatworks-and-Marina-v1.0.1.zip"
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
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python Package.py <published NMVI drop-in ZIP>")
    nmvi = Path(sys.argv[1]).read_bytes()
    if hashlib.sha256(nmvi).hexdigest() != "789e24c6eac847f65a31224150f927dc900b1e7f2f8b2889fc194780192085a4":
        raise SystemExit("Use the published NMVI drop-in ZIP for build 1794606036.")
    payload = {name: path.read_bytes() for name, path in files.items()}
    with ZipFile(BytesIO(nmvi)) as dependency:
        for entry in dependency.infolist():
            if entry.filename in payload:
                raise SystemExit(f"Duplicate package path: {entry.filename}")
            payload[entry.filename] = dependency.read(entry)
    archive.parent.mkdir(exist_ok=True)
    with ZipFile(archive, "w", ZIP_DEFLATED, compresslevel=9) as package:
        for name, content in sorted(payload.items()):
            entry = ZipInfo(name, (2026, 12, 17, 0, 0, 0))
            entry.compress_type = ZIP_DEFLATED
            entry.external_attr = 0o644 << 16
            package.writestr(entry, content)
    print(f"{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}")
