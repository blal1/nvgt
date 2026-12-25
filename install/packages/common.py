# Functions that the scripts in this directory share.

import hashlib
from pathlib import Path

def read_version(version_file):
	"""Returns the version for people such as 0.90.0-dev or 0.90.0, and the form that the names of the released files contain, which must match build/ci_set_version.py."""
	version = Path(version_file).read_text(encoding="utf-8").strip().removesuffix("-stable")
	if not version or not version[0].isdigit(): raise ValueError(f"{version_file} contains no version")
	return version, version.replace("-", "_")

def sha256(path):
	digest = hashlib.sha256()
	with open(path, "rb") as f:
		while chunk := f.read(1 << 20): digest.update(chunk)
	return digest.hexdigest()

def write_text(path, text):
	path = Path(path)
	path.parent.mkdir(parents=True, exist_ok=True)
	path.write_bytes(text.encode("utf-8")) # Always with the line endings of Unix, also when run on Windows.
	print(f"Wrote {path}")
