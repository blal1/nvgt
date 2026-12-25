"""Makes a Debian package (.deb) from a release directory for Linux, such as the content of nvgt_<version>.tar.gz. It only needs Python, so it runs on any system."""

import argparse
import gzip
import hashlib
import io
import os
import re
import struct
import tarfile
import time
from pathlib import Path

from common import read_version

HERE = Path(__file__).resolve().parent
INSTALL_DIR = "usr/lib/nvgt"
LIBC = {"libc.so.6", "libm.so.6", "libdl.so.2", "libpthread.so.0", "librt.so.1", "ld-linux-x86-64.so.2", "ld-linux-aarch64.so.1"}
# The packages that contain the libraries of the system. Some were renamed with the transition to 64-bit times, their old names come second.
PACKAGES = {
	"libgcc_s.so.1": "libgcc-s1",
	"libstdc++.so.6": "libstdc++6",
	"libasound.so.2": "libasound2t64 | libasound2",
	"libcrypto.so.3": "libssl3t64 | libssl3",
	"libcurl.so.4": "libcurl4t64 | libcurl4",
	"libdbus-1.so.3": "libdbus-1-3",
	"libexpat.so.1": "libexpat1",
	"libfontconfig.so.1": "libfontconfig1",
	"libglib-2.0.so.0": "libglib2.0-0t64 | libglib2.0-0",
	"libpcre.so.3": "libpcre3",
	"libspeechd.so.2": "libspeechd2",
	"libssl.so.3": "libssl3t64 | libssl3",
	"libsystemd.so.0": "libsystemd0",
	"libudev.so.1": "libudev1",
	"libX11.so.6": "libx11-6",
	"libz.so.1": "zlib1g",
}
# The version of GCC that introduced each version of the symbols of libstdc++, see https://gcc.gnu.org/onlinedocs/libstdc++/manual/abi.html.
LIBSTDCXX = [((3, 4, 26), "9"), ((3, 4, 28), "10"), ((3, 4, 29), "11"), ((3, 4, 30), "12"), ((3, 4, 31), "13.1"), ((3, 4, 32), "13.2"), ((3, 4, 33), "14"), ((3, 4, 34), "15")]
# NVGT opens these while it runs and does without them if they are missing, as on a server.
RECOMMENDS = ["libasound2t64 | libasound2", "libfontconfig1", "libpulse0", "libspeechd2", "libx11-6", "libxcursor1", "libxext6", "libxi6", "libxkbcommon0", "libxrandr2", "speech-dispatcher", "zenity | kdialog"]
DESCRIPTION = """toolkit for making audio games
 The NonVisual Gaming Toolkit (NVGT) runs games written in AngelScript and
 compiles them into programs for Windows, macOS, Linux, Android and iOS. It is
 made for games that are played by ear, and contains sound, speech, input,
 networking and many other functions.
 .
 Type "man nvgt" for its options."""

class elf_file:
	"""The architecture of a 64-bit ELF file, the libraries it needs and the versions of their symbols."""
	def __init__(self, data):
		if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1: raise ValueError("not a 64-bit little endian ELF file")
		self.machine, = struct.unpack_from("<H", data, 18)
		header_offset, = struct.unpack_from("<Q", data, 32)
		header_size, header_count = struct.unpack_from("<HH", data, 54)
		segments, dynamic = [], {}
		self.needed, self.soname, self.versions = [], "", set()
		dynamic_range = None
		for i in range(header_count):
			kind, _, offset, address, _, file_size = struct.unpack_from("<IIQQQQ", data, header_offset + i * header_size)
			if kind == 1: segments.append((address, offset, file_size))
			elif kind == 2: dynamic_range = (offset, file_size)
		if not dynamic_range: return
		def file_offset(address):
			for start, offset, size in segments:
				if start <= address < start + size: return address - start + offset
			raise ValueError("an address is outside of the file")
		needed = []
		for position in range(dynamic_range[0], sum(dynamic_range), 16):
			tag, value = struct.unpack_from("<qQ", data, position)
			if tag == 0: break
			if tag == 1: needed.append(value)
			else: dynamic[tag] = value
		if 5 not in dynamic: return
		strings = file_offset(dynamic[5])
		def string(offset): return data[strings + offset:data.index(b"\0", strings + offset)].decode("utf-8")
		self.needed = [string(i) for i in needed]
		if 14 in dynamic: self.soname = string(dynamic[14])
		if 0x6ffffffe in dynamic:
			position = file_offset(dynamic[0x6ffffffe])
			for _ in range(dynamic.get(0x6fffffff, 0)):
				_, count, _, auxiliary, following = struct.unpack_from("<HHIII", data, position)
				auxiliary += position
				for _ in range(count):
					name, next_auxiliary = struct.unpack_from("<II", data, auxiliary + 8)
					self.versions.add(string(name))
					auxiliary += next_auxiliary
				position += following

def dependencies(files, bundled):
	"""Returns the packages that the given ELF files need, except for the libraries that NVGT comes with, and the libraries whose package isn't known."""
	needed, versions = set(), set()
	for f in files:
		needed.update(f.needed)
		versions |= f.versions
	def newest(prefix):
		found = [tuple(int(n) for n in m[1].split(".")) for v in versions if (m := re.fullmatch(prefix + r"_([0-9.]+)", v))]
		return max(found, default=None)
	packages, unknown = set(), []
	for library in sorted(needed - bundled):
		if library in LIBC:
			version = newest("GLIBC")
			packages.add("libc6" + (f" (>= {'.'.join(str(n) for n in version[:2])})" if version else ""))
		elif library == "libstdc++.so.6":
			version = newest("GLIBCXX")
			gcc = next((gcc for symbols, gcc in LIBSTDCXX if version and version <= symbols), None)
			if version and not gcc: raise ValueError(f"the version of GCC that introduced GLIBCXX_{'.'.join(str(n) for n in version)} must be added to LIBSTDCXX")
			packages.add("libstdc++6" + (f" (>= {gcc})" if gcc else ""))
		elif library in PACKAGES: packages.add(PACKAGES[library])
		else: unknown.append(library)
	return sorted(packages), unknown

def find_dependencies(release):
	"""Returns the architecture, the packages that NVGT needs to start and those that only plugins need."""
	program = elf_file((release / "nvgt").read_bytes())
	architecture = {62: "amd64", 183: "arm64"}.get(program.machine)
	if not architecture: raise ValueError(f"NVGT was built for an unknown machine ({program.machine})")
	libraries = {}
	for path in sorted((release / "lib").glob("*.so*")):
		try: library = elf_file(path.read_bytes())
		except ValueError: continue
		libraries[path.name] = library
		if library.soname: libraries.setdefault(library.soname, library)
	required, pending = {}, [n for n in program.needed if n in libraries]
	while pending:
		name = pending.pop()
		if name in required: continue
		required[name] = libraries[name]
		pending += [n for n in libraries[name].needed if n in libraries]
	bundled = set(libraries)
	depends, unknown = dependencies([program, *required.values()], bundled)
	if unknown: raise ValueError(f"the packages of these libraries must be added to PACKAGES: {', '.join(unknown)}")
	recommends, unknown = dependencies([l for n, l in libraries.items() if n not in required], bundled)
	for library in unknown: print(f"Warning: a plugin needs {library}, whose package is not known")
	known = {re.sub(r" \(.*", "", d) for d in depends}
	recommends = sorted({r for r in recommends + RECOMMENDS if re.sub(r" \(.*", "", r) not in known})
	return architecture, depends, recommends

class tar_builder:
	"""A compressed tar archive in memory, whose files all belong to root."""
	def __init__(self, timestamp):
		self.timestamp = timestamp
		self.buffer = io.BytesIO()
		self.tar = tarfile.open(fileobj=self.buffer, mode="w:xz", format=tarfile.GNU_FORMAT)
		self.directories = set()
		self.sums = []
		self.size = 0 # In KiB as Debian counts it.
	def info(self, name, kind, mode):
		info = tarfile.TarInfo("./" + name)
		info.type, info.mode, info.mtime, info.uname, info.gname = kind, mode, self.timestamp, "root", "root"
		return info
	def add_directories(self, name):
		parts = name.split("/")[:-1]
		for i in range(len(parts) + 1):
			directory = "/".join(parts[:i])
			if directory in self.directories: continue
			self.directories.add(directory)
			self.tar.addfile(self.info(directory, tarfile.DIRTYPE, 0o755))
			self.size += 1
	def add(self, name, data, mode=0o644):
		self.add_directories(name)
		info = self.info(name, tarfile.REGTYPE, mode)
		info.size = len(data)
		self.tar.addfile(info, io.BytesIO(data))
		self.sums.append(f"{hashlib.md5(data).hexdigest()}  {name}\n")
		self.size += (len(data) + 1023) // 1024
	def link(self, name, target):
		self.add_directories(name)
		info = self.info(name, tarfile.SYMTYPE, 0o777)
		info.linkname = target
		self.tar.addfile(info)
		self.size += 1
	def finish(self):
		self.tar.close()
		return self.buffer.getvalue()

def ar_archive(members, timestamp):
	result = b"!<arch>\n"
	for name, data in members:
		result += f"{name:<16}{timestamp:<12}{0:<6}{0:<6}{'100644':<8}{len(data):<10}`\n".encode("ascii") + data
		if len(data) % 2: result += b"\n"
	return result

def text_file(path):
	return path.read_bytes().replace(b"\r\n", b"\n") # A checkout on Windows can have changed the line endings.

def debian_version(version, build_number):
	# The tilde makes 0.90.0~dev older than 0.90.0. The number of the build distinguishes development versions, which would otherwise all look the same to apt.
	numbers, _, stage = version.partition("-")
	result = numbers + (f"~{stage}" + (f".{build_number}" if build_number else "") if stage else "")
	if not re.fullmatch(r"[0-9][A-Za-z0-9.+~]*", result): raise ValueError(f"{result} is not a valid version of a Debian package")
	return result

def make_deb(release, version, maintainer, homepage, license_file, build_number=0, timestamp=None):
	release = Path(release)
	timestamp = int(os.environ.get("SOURCE_DATE_EPOCH", time.time())) if timestamp is None else timestamp
	for required in ["nvgt", "include", "lib", "stub"]:
		if not (release / required).exists(): raise FileNotFoundError(f"{release} contains no {required}")
	if not re.fullmatch(r"[^<>\n]+ <[^<>@\s]+@[^<>@\s]+>", maintainer): raise ValueError("the maintainer must have the form Name <address>")
	architecture, depends, recommends = find_dependencies(release)
	data = tar_builder(timestamp)
	for path in sorted(release.rglob("*")):
		if path.is_file(): data.add(f"{INSTALL_DIR}/{path.relative_to(release).as_posix()}", path.read_bytes(), 0o755 if path == release / "nvgt" else 0o644)
	data.link("usr/bin/nvgt", "../lib/nvgt/nvgt")
	data.add("usr/share/applications/nvgt.desktop", text_file(HERE / "linux" / "nvgt.desktop"))
	data.add("usr/share/mime/packages/nvgt.xml", text_file(HERE / "linux" / "nvgt.xml"))
	data.add("usr/share/man/man1/nvgt.1.gz", gzip.compress(text_file(HERE / "linux" / "nvgt.1"), 9, mtime=0))
	data.add("usr/share/doc/nvgt/copyright", text_file(Path(license_file)))
	content = data.finish()
	package_version = debian_version(version, build_number)
	fields = [("Package", "nvgt"), ("Version", package_version), ("Architecture", architecture), ("Maintainer", maintainer), ("Installed-Size", data.size), ("Depends", ", ".join(depends)), ("Recommends", ", ".join(recommends)), ("Section", "devel"), ("Priority", "optional"), ("Homepage", homepage), ("Description", DESCRIPTION)]
	control = tar_builder(timestamp)
	control.add("control", "".join(f"{name}: {value}\n" for name, value in fields if value != "").encode("utf-8"))
	control.add("md5sums", "".join(data.sums).encode("utf-8"))
	return architecture, ar_archive([("debian-binary", b"2.0\n"), ("control.tar.xz", control.finish()), ("data.tar.xz", content)], timestamp)

def main():
	root = HERE.parent.parent
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("release", help="the directory that contains nvgt, include, lib and stub")
	parser.add_argument("--maintainer", required=True, help="who is responsible for the package, as Name <address>")
	parser.add_argument("--homepage", default="https://nvgt.dev")
	parser.add_argument("--version-file", default=root / "version")
	parser.add_argument("--license", default=root / "license.md")
	parser.add_argument("--build-number", type=int, default=0, help="added to the version of development builds, must become larger with each of them")
	parser.add_argument("--output", default=".", help="the directory for the package")
	args = parser.parse_args()
	version, file_version = read_version(args.version_file)
	architecture, package = make_deb(args.release, version, args.maintainer, args.homepage, args.license, args.build_number)
	output = Path(args.output)
	output.mkdir(parents=True, exist_ok=True)
	path = output / f"nvgt_{file_version}_{architecture}.deb"
	path.write_bytes(package)
	print(f"Wrote {path}")

if __name__ == "__main__":
	main()
