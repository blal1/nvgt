"""Tests an archive made by make_library.py the way a user would: unpacks it, compiles the C programs against what is in it and runs them, then the tests and the example in Python. Nothing is heard. On Windows it must run in a developer command prompt of Visual Studio. Usage: python3 test_library.py archive"""

import argparse
import ctypes
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent

def run(command, **args):
	print("+", " ".join(str(c) for c in command), flush=True)
	subprocess.run([str(c) for c in command], check=True, timeout=900, **args)

def check_exports(library, header):
	names = re.findall(r"^NVGT_API .*?NVGT_CALL (nvgt_\w+)\(", header.read_text(encoding="utf-8"), re.MULTILINE)
	if len(names) < 50: raise ValueError("the functions in the header were not recognized")
	loaded = ctypes.CDLL(str(library))
	missing = [n for n in names if not hasattr(loaded, n)]
	if missing: raise ValueError(f"the library doesn't export {', '.join(missing)}")
	print(f"All {len(names)} functions of the header are exported")

def check_linux(library):
	# Anything else that it exported could collide with the libraries of the program.
	symbols = subprocess.run(["nm", "-D", "--defined-only", "--format=posix", str(library)], check=True, capture_output=True, text=True).stdout.splitlines()
	allowed = r"(nvgt_\w+|ma_node_\w+|g_soundsystem_last_error|g_audio_engine|_Z10init_soundv|_ZN3JPH12AssertFailedE)(@.*)?"
	extra = [s.split()[0] for s in symbols if not re.fullmatch(allowed, s.split()[0])]
	if extra: raise ValueError(f"the library exports {len(extra)} symbols that linux_exports.txt doesn't contain, such as {', '.join(extra[:10])}")
	from make_deb import dependencies, elf_file
	file = elf_file(library.read_bytes())
	packages, unknown = dependencies([file], set())
	if file.soname != "libnvgt.so" or unknown: raise ValueError(f"the soname is {file.soname!r}, and these libraries aren't part of a usual system: {unknown}")
	print("It needs", ", ".join(packages))

def check_mac(library):
	lines = subprocess.run(["otool", "-L", str(library)], check=True, capture_output=True, text=True).stdout.splitlines()
	needed = [l.split(" (")[0].strip() for l in lines if l.startswith("\t")]
	wrong = [n for n in needed if not n.startswith(("/usr/lib/", "/System/", "@rpath/libnvgt.dylib"))]
	if wrong or "@rpath/libnvgt.dylib" not in needed: raise ValueError(f"wrong install name or dependencies: {needed}")

def compile_program(source, directory, output):
	if sys.platform == "win32":
		run(["cl", "/nologo", "/W3", source, "/I", directory, directory / "nvgt.lib", f"/Fe:{output}.exe", f"/Fo:{output}.obj"])
		return output.with_suffix(".exe")
	run(["cc", "-Wall", source, "-I", directory, "-L", directory, "-lnvgt", "-lm", "-lpthread", f"-Wl,-rpath,{directory}", "-o", output])
	return output

def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("archive", type=Path)
	parser.add_argument("--require", help="languages whose bindings must be tested, such as csharp,rust; others are left out if their tools are missing")
	args = parser.parse_args()
	with tempfile.TemporaryDirectory(prefix="nvgt_library_", ignore_cleanup_errors=True) as temporary:
		# Outside of the repository, so that nothing is found in it by accident.
		shutil.unpack_archive(args.archive.resolve(), temporary)
		directory, = Path(temporary).resolve().iterdir()
		library = next(directory / n for n in ["nvgt.dll", "libnvgt.so", "libnvgt.dylib"] if (directory / n).exists())
		if sys.platform == "linux": check_linux(library)
		elif sys.platform == "darwin": check_mac(library)
		run([sys.executable, __file__, "--exports", library, directory / "nvgt_library.h"]) # In a process of its own, as the library can't be unloaded.
		for source, arguments in [(ROOT / "library/test/test.c", [ROOT]), (directory / "example/embed.c", [])]:
			run([compile_program(source, directory, directory / source.stem), *arguments], cwd=directory)
		run([sys.executable, ROOT / "library/test/test.py", library], cwd=directory)
		run([sys.executable, directory / "example/embed.py", library], cwd=directory)
		bindings = directory / "bindings/test.py"
		if bindings.exists(): run([sys.executable, bindings, library, *(["--require", args.require] if args.require else [])], cwd=directory)
	print("Everything works")

if __name__ == "__main__":
	os.environ["PYTHONDONTWRITEBYTECODE"] = "1"
	if sys.argv[1:2] == ["--exports"]: check_exports(Path(sys.argv[2]), Path(sys.argv[3]))
	else: main()
