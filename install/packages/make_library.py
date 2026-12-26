"""Packs NVGT as a shared library, with everything that a program in another language needs to use it, into an archive. Build the library first, see doc/src/advanced/Using NVGT from Other Languages.md."""

import argparse
import subprocess
import tarfile
import zipfile
from pathlib import Path

from common import read_version, sha256

ROOT = Path(__file__).resolve().parent.parent.parent
LIBRARIES = {"windows": "nvgt.dll", "windows_arm64": "nvgt.dll", "linux": "libnvgt.so", "linux_arm64": "libnvgt.so", "mac": "libnvgt.dylib"}

def list_directory(root, directory, name):
	# Only what belongs to the repository, not what building or running the examples left behind.
	paths = subprocess.run(["git", "-C", str(root), "ls-files", "-z", "--", directory], check=True, capture_output=True).stdout.decode("utf-8").split("\0")
	return [(name + path.removeprefix(directory), root / path) for path in sorted(paths) if path]

def list_files(root, library, import_library, licenses):
	"""Returns the names in the archive and the paths of its files."""
	files = [(library.name, library), ("nvgt_library.h", root / "library/nvgt_library.h"), ("license.md", root / "license.md"), ("3rd_party_licenses.html", licenses)]
	if import_library: files.append(("nvgt.lib", import_library))
	files += list_directory(root, "release/include", "include") # The library looks for these beside itself.
	files += list_directory(root, "library/example", "example")
	files += list_directory(root, "library/bindings", "bindings")
	for name, path in files:
		if not path.is_file(): raise FileNotFoundError(f"{path} is missing")
	return files

def make_archive(path, directory, files):
	path.parent.mkdir(parents=True, exist_ok=True)
	if path.suffix == ".zip":
		with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
			for name, source in files: archive.write(source, f"{directory}/{name}")
		return
	def owned_by_root(info):
		info.uid = info.gid = 0
		info.uname = info.gname = "root"
		return info
	with tarfile.open(path, "w:gz") as archive:
		for name, source in files: archive.add(source, f"{directory}/{name}", filter=owned_by_root)

def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("platform", choices=LIBRARIES)
	parser.add_argument("--library", type=Path, help="by default the one in the release directory")
	parser.add_argument("--import-library", type=Path, help="nvgt.lib, required on Windows")
	parser.add_argument("--licenses", type=Path, default=ROOT / "doc/OSL/3rd_party_licenses.html", help="what doc/OSL/make_osl_document.py makes")
	parser.add_argument("--version-file", default=ROOT / "version")
	parser.add_argument("--output", type=Path, default=Path("."), help="the directory for the archive")
	args = parser.parse_args()
	windows = args.platform.startswith("windows")
	if windows != bool(args.import_library): parser.error("--import-library is required on Windows, and only there")
	library = args.library or ROOT / "release" / LIBRARIES[args.platform]
	name = f"nvgt_{read_version(args.version_file)[1]}_library_{args.platform}"
	path = args.output / (name + (".zip" if windows else ".tar.gz"))
	make_archive(path, name, list_files(ROOT, library, args.import_library, args.licenses))
	print(f"Wrote {path}: {path.stat().st_size} bytes, the library alone has {library.stat().st_size}, SHA-256 {sha256(path)}")

if __name__ == "__main__":
	main()
