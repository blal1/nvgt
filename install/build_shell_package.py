"""Build the Windows 11 Sparse Package (nvgt_shell.msix) for NVGT's modern context menu."""

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path


def parse_msix_version(version_file: Path) -> str:
    raw = version_file.read_text(encoding="utf-8").strip()
    numeric = raw.split("-")[0]
    parts = [int(p) for p in re.findall(r"\d+", numeric)[:4]]
    while len(parts) < 4:
        parts.append(0)
    # MSIX requires each version field to fit in uint16 (0..65535).
    parts = [max(0, min(65535, p)) for p in parts]
    return ".".join(str(p) for p in parts)


def find_makeappx() -> Path:
    found = shutil.which("makeappx.exe") or shutil.which("makeappx")
    if found:
        return Path(found)
    kits_root = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Windows Kits" / "10" / "bin"
    if kits_root.is_dir():
        candidates = sorted(kits_root.glob("*/x64/makeappx.exe"), reverse=True)
        if not candidates:
            candidates = sorted(kits_root.glob("*/arm64/makeappx.exe"), reverse=True)
        if candidates:
            return candidates[0]
    raise FileNotFoundError("makeappx.exe was not found in PATH or Windows Kits.")


def write_minimal_png(path: Path, width: int, height: int, rgba: tuple[int, int, int, int]) -> None:
    """Write a valid RGBA PNG using only Python's stdlib (no Pillow required)."""
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    r, g, b, a = rgba
    row = bytes([0]) + bytes([r, g, b, a]) * width
    raw = row * height
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def ensure_assets(assets_dir: Path) -> None:
    specs = {
        "StoreLogo.png": (50, 50),
        "Square44x44Logo.png": (44, 44),
        "Square150x150Logo.png": (150, 150),
    }
    for filename, (w, h) in specs.items():
        target = assets_dir / filename
        if not target.is_file():
            write_minimal_png(target, w, h, (28, 86, 156, 255))


def build_package(repo_root: Path, output: Path, arch: str, publisher: str) -> None:
    template_dir = repo_root / "install" / "win11_context_menu"
    template_path = template_dir / "AppxManifest.xml.in"
    assets_dir = template_dir / "Assets"
    ensure_assets(assets_dir)

    msix_version = parse_msix_version(repo_root / "version")
    manifest = template_path.read_text(encoding="utf-8")
    manifest = manifest.replace("@NVGT_PUBLISHER@", publisher)
    manifest = manifest.replace("@NVGT_MSIX_VERSION@", msix_version)
    manifest = manifest.replace("@NVGT_ARCH@", arch)

    makeappx = find_makeappx()
    output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="nvgt_msix_") as tmp:
        stage = Path(tmp)
        (stage / "AppxManifest.xml").write_text(manifest, encoding="utf-8")
        shutil.copytree(assets_dir, stage / "Assets")
        cmd = [str(makeappx), "pack", "/d", str(stage), "/p", str(output), "/nv", "/o"]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f"makeappx failed ({res.returncode}):\n{res.stdout}\n{res.stderr}")


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Build NVGT Windows 11 context menu sparse MSIX package.")
    parser.add_argument("--arch", choices=["x64", "arm64"], default="x64", help="Target ProcessorArchitecture.")
    parser.add_argument(
        "--publisher",
        default="CN=Sam Tupy Productions",
        help="Publisher subject matching the signing certificate.",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=repo_root / "release" / "nvgt_shell.msix",
        help="Output .msix file path.",
    )
    args = parser.parse_args()
    build_package(repo_root, args.output.resolve(), args.arch, args.publisher)
    print(f"Built sparse MSIX package: {args.output.resolve()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
