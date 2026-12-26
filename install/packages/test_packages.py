"""Tests the scripts in this directory with made-up releases: python3 install/packages/test_packages.py. The part about apt needs gpg, and is skipped without it and on Windows, where the gpg of Git doesn't understand the paths."""

import gzip
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest
import xml.etree.ElementTree as ElementTree
import zipfile
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import make_apt_repository
import make_deb
import make_library
import make_manifests

def make_elf(needed, soname="", versions=(), machine=62):
	"""Builds an ELF file that has only what the dynamic linker reads to find libraries."""
	strings, offsets = b"\0", {}
	for s in [*needed, soname, *versions, "libc.so.6"]:
		offsets[s] = len(strings)
		strings += s.encode() + b"\0"
	base, start = 0x400000, 64 + 2 * 56
	verneed = struct.pack("<HHIII", 1, len(versions), offsets["libc.so.6"], 16, 0) + b"".join(struct.pack("<IHHII", 0, 0, 2, offsets[v], 16 if i + 1 < len(versions) else 0) for i, v in enumerate(versions))
	entries = [(1, offsets[n]) for n in needed] + ([(14, offsets[soname])] if soname else []) + [(5, base + start), (0x6ffffffe, base + start + len(strings)), (0x6fffffff, 1), (0, 0)]
	dynamic = b"".join(struct.pack("<qQ", *e) for e in entries)
	dynamic_offset = start + len(strings) + len(verneed)
	size = dynamic_offset + len(dynamic)
	header = b"\x7fELF\x02\x01\x01" + bytes(9) + struct.pack("<HHIQQQIHHHHHH", 3, machine, 1, 0, 64, 0, 0, 64, 56, 2, 0, 0, 0)
	segments = struct.pack("<IIQQQQQQ", 1, 4, 0, base, base, size, size, 4096) + struct.pack("<IIQQQQQQ", 2, 4, dynamic_offset, base + dynamic_offset, base + dynamic_offset, len(dynamic), len(dynamic), 8)
	return header + segments + strings + verneed + dynamic

def read_ar(data):
	assert data[:8] == b"!<arch>\n"
	members, position = {}, 8
	while position < len(data):
		header = data[position:position + 60]
		assert header[58:] == b"`\n"
		size = int(header[48:58])
		members[header[:16].decode().strip()] = data[position + 60:position + 60 + size]
		position += 60 + size + size % 2
	return members

class package_tests(unittest.TestCase):
	def setUp(self):
		self.temporary = tempfile.TemporaryDirectory(ignore_cleanup_errors=True)
		self.addCleanup(self.temporary.cleanup)
		self.root = Path(self.temporary.name)
		self.license = self.root / "license.md"
		self.license.write_text("License\n")
	def release(self, program=None):
		files = {
			"nvgt": program or make_elf(["libarchive.so.13", "libstdc++.so.6", "libc.so.6"], versions=["GLIBC_2.9", "GLIBC_2.34", "GLIBCXX_3.4.29", "CXXABI_1.3"]),
			"include/form.nvgt": b"// form\r\n",
			"lib/libarchive.so.13": make_elf(["libz.so.1", "libc.so.6"], "libarchive.so.13", ["GLIBC_2.35"]),
			"lib/libplugin.so": make_elf(["libcurl.so.4", "libarchive.so.13", "libsomething.so.1"]),
			"lib/readme.so.txt": b"not a library",
			"stub/nvgt_linux.bin": b"stub",
		}
		for name, data in files.items():
			path = self.root / "release" / name
			path.parent.mkdir(parents=True, exist_ok=True)
			path.write_bytes(data)
		return self.root / "release"
	def make_deb(self, version="0.90.0-dev", build_number=7, **args):
		return make_deb.make_deb(self.release(**args), version, "Someone <someone@example.com>", "https://example.com", self.license, build_number, 1700000000)
	def test_deb(self):
		architecture, data = self.make_deb()
		self.assertEqual((architecture, data), self.make_deb(), "the same files must give the same package")
		self.assertEqual(architecture, "amd64")
		members = read_ar(data)
		self.assertEqual(list(members), ["debian-binary", "control.tar.xz", "data.tar.xz"])
		self.assertEqual(members["debian-binary"], b"2.0\n")
		with tarfile.open(fileobj=io.BytesIO(members["data.tar.xz"])) as tar:
			entries = {m.name: m for m in tar}
			contents = {n.removeprefix("./"): tar.extractfile(m).read() for n, m in entries.items() if m.isfile()}
		self.assertTrue(all(m.uid == m.gid == 0 and m.uname == "root" for m in entries.values()))
		self.assertEqual(entries["./usr/lib/nvgt/nvgt"].mode, 0o755)
		self.assertEqual(entries["./usr/lib/nvgt/stub/nvgt_linux.bin"].mode, 0o644)
		self.assertTrue(entries["./usr/bin/nvgt"].issym())
		self.assertEqual(os.path.normpath("usr/bin/" + entries["./usr/bin/nvgt"].linkname).replace("\\", "/"), "usr/lib/nvgt/nvgt")
		names = list(entries)
		for name in names: # dpkg needs each directory before what is in it.
			if "/" in name: self.assertLess(names.index(name.rpartition("/")[0]), names.index(name))
		self.assertEqual(contents["usr/lib/nvgt/include/form.nvgt"], b"// form\r\n")
		self.assertIn(b".TH NVGT 1", gzip.decompress(contents["usr/share/man/man1/nvgt.1.gz"]))
		self.assertNotIn(b"\r", contents["usr/share/applications/nvgt.desktop"])
		mime = ElementTree.fromstring(contents["usr/share/mime/packages/nvgt.xml"])
		self.assertIn(f"MimeType={mime[0].get('type')};".encode(), contents["usr/share/applications/nvgt.desktop"])
		with tarfile.open(fileobj=io.BytesIO(members["control.tar.xz"])) as tar:
			control = tar.extractfile("./control").read().decode()
			sums = dict(reversed(l.split("  ")) for l in tar.extractfile("./md5sums").read().decode().splitlines())
		self.assertEqual(sums, {n: hashlib.md5(d).hexdigest() for n, d in contents.items()})
		self.assertIn("Version: 0.90.0~dev.7\n", control)
		self.assertIn("Depends: libc6 (>= 2.35), libstdc++6 (>= 11), zlib1g\n", control)
		recommends = re.search("^Recommends: (.*)$", control, re.MULTILINE)[1].split(", ")
		self.assertIn("libcurl4t64 | libcurl4", recommends)
		self.assertNotIn("zlib1g", recommends)
		for line in control.partition("Description: ")[2].splitlines()[1:]: self.assertRegex(line, r"^ (\.|\S.*)$")
	def test_deb_errors(self):
		self.assertEqual(make_deb.debian_version("1.2.0", 7), "1.2.0") # Only development versions get the number of the build.
		self.assertEqual(self.make_deb(program=make_elf(["libc.so.6"], machine=183))[0], "arm64")
		with self.assertRaisesRegex(ValueError, "libnew.so.1"): self.make_deb(program=make_elf(["libnew.so.1"]))
		with self.assertRaises(ValueError): self.make_deb(program=b"#!/bin/sh")
		with self.assertRaises(ValueError): make_deb.make_deb(self.release(), "1.0", "nobody", "", self.license)
	def run_manifests(self, version, tag, names):
		packages = self.root / "packages"
		for name in names:
			path = packages / (name + "_package") / name
			path.parent.mkdir(parents=True)
			path.write_bytes(name.encode())
		(self.root / "version").write_text(version + "\n")
		output = self.root / "manifests"
		with mock.patch.object(sys, "argv", ["make_manifests.py", str(packages), "--repository-url", "https://github.com/someone/something", "--tag", tag, "--publisher", "Some: \"one\"", "--winget-id", "Someone.NVGT", "--version-file", str(self.root / "version"), "--output", str(output)]): make_manifests.main()
		return output
	def test_manifests(self):
		names = ["NVGT_1.2.0.exe", "nvgt_1.2.0_arm64.exe", "nvgt_1.2.0.dmg"]
		output = self.run_manifests("1.2.0-stable", "v1.2.0", names)
		hashes = [hashlib.sha256(n.encode()).hexdigest() for n in names]
		scoop = json.loads((output / "scoop/nvgt.json").read_text())
		self.assertEqual(scoop["architecture"]["64bit"], {"url": "https://github.com/someone/something/releases/download/v1.2.0/NVGT_1.2.0.exe", "hash": hashes[0]})
		self.assertEqual(scoop["autoupdate"]["architecture"]["arm64"]["url"], "https://github.com/someone/something/releases/download/v$version/nvgt_$version_arm64.exe")
		cask = (output / "homebrew/Casks/nvgt.rb").read_text()
		self.assertIn(f'sha256 "{hashes[2]}"', cask)
		self.assertIn("/v#{version}/nvgt_#{version}.dmg", cask)
		winget = output / "winget/manifests/s/Someone/NVGT/1.2.0"
		self.assertEqual(sorted(p.name for p in winget.iterdir()), ["Someone.NVGT.installer.yaml", "Someone.NVGT.locale.en-US.yaml", "Someone.NVGT.yaml"])
		installer = (winget / "Someone.NVGT.installer.yaml").read_text()
		self.assertIn(hashes[1].upper(), installer)
		self.assertNotIn("DisplayVersion", installer)
	def test_manifests_development(self):
		output = self.run_manifests("1.2.0-dev", "latest", ["nvgt_1.2.0_dev.exe"])
		scoop = json.loads((output / "scoop/nvgt.json").read_text())
		self.assertNotIn("autoupdate", scoop)
		self.assertFalse((output / "homebrew").exists())
		self.assertIn('DisplayVersion: "1.2.0"', (output / "winget/manifests/s/Someone/NVGT/1.2.0-dev/Someone.NVGT.installer.yaml").read_text())
	def test_manifests_without_files(self):
		with self.assertRaises(SystemExit): self.run_manifests("1.2.0", "1.2.0", ["other.exe"])
	def test_library(self):
		for name in ["library/nvgt_library.h", "license.md", "release/include/form.nvgt", "library/example/embed.c", "library/example/left_by_a_build.obj", "library/bindings/a/b.txt", "3rd_party_licenses.html", "libnvgt.so", "nvgt.dll", "nvgt.lib"]:
			path = self.root / name
			path.parent.mkdir(parents=True, exist_ok=True)
			path.write_text(name)
		def git(*args): subprocess.run(["git", "-C", str(self.root), *args], check=True, capture_output=True)
		git("init")
		git("add", "library/example/embed.c", "library/bindings", "release/include")
		def content(library, import_library, archive):
			files = make_library.list_files(self.root, self.root / library, import_library, self.root / "3rd_party_licenses.html")
			make_library.make_archive(self.root / archive, "nvgt_library", files)
			return {n.removeprefix("nvgt_library/") for n in (zipfile.ZipFile(self.root / archive).namelist() if archive.endswith(".zip") else tarfile.open(self.root / archive).getnames())}
		common = {"nvgt_library.h", "license.md", "3rd_party_licenses.html", "include/form.nvgt", "example/embed.c", "bindings/a/b.txt"}
		self.assertEqual(content("libnvgt.so", None, "output/library.tar.gz"), common | {"libnvgt.so"})
		self.assertEqual(content("nvgt.dll", self.root / "nvgt.lib", "output/library.zip"), common | {"nvgt.dll", "nvgt.lib"})
		with self.assertRaises(FileNotFoundError): content("libnvgt.dylib", None, "output/mac.tar.gz")
	@unittest.skipUnless(shutil.which("gpg") and sys.platform != "win32", "gpg is not available")
	def test_apt(self):
		home = self.root / "gpg"
		home.mkdir(mode=0o700)
		def gpg(*args): return subprocess.run(["gpg", "--homedir", str(home), "--batch", "--no-tty", "--pinentry-mode", "loopback", "--passphrase", "secret", *args], check=True, capture_output=True).stdout
		gpg("--quick-generate-key", "Test <test@example.com>", "rsa3072", "sign", "never")
		key = gpg("--armor", "--export-secret-keys").decode()
		output, packages = self.root / "apt", []
		for number in [7, 8]:
			packages.append(self.root / f"{number}.deb")
			packages[-1].write_bytes(self.make_deb(build_number=number)[1])
			make_apt_repository.make_repository(output, packages[-1:], "https://example.com/apt", "dev", key, "secret")
		dist = output / "dists/dev"
		index = (dist / "main/binary-amd64/Packages").read_bytes()
		stanzas = index.decode().split("\n\n")
		self.assertEqual(len(stanzas), 2, "the first package must still be there")
		for stanza, package in zip(stanzas, packages):
			fields = dict(l.split(": ", 1) for l in stanza.strip().splitlines() if not l.startswith(" "))
			data = (output / fields["Filename"]).read_bytes()
			self.assertEqual(data, package.read_bytes())
			self.assertEqual((int(fields["Size"]), fields["SHA256"]), (len(data), hashlib.sha256(data).hexdigest()))
		self.assertEqual(gzip.decompress((dist / "main/binary-amd64/Packages.gz").read_bytes()), index)
		release = (dist / "Release").read_text()
		for digest, size, name in re.findall(r"^ (\S+) (\d+) (\S+)$", release, re.MULTILINE):
			data = (dist / name).read_bytes()
			self.assertEqual((digest, int(size)), (hashlib.sha256(data).hexdigest(), len(data)))
		gpg("--no-default-keyring", "--keyring", str(output / "nvgt.gpg"), "--verify", str(dist / "Release.gpg"), str(dist / "Release"))
		self.assertEqual(gpg("--decrypt", str(dist / "InRelease")).decode().replace("\r\n", "\n"), release)
		self.assertNotIn(b"PRIVATE", (output / "nvgt.gpg").read_bytes())
		self.assertIn("Signed-By: /etc/apt/keyrings/nvgt.gpg\n", (output / "nvgt-dev.sources").read_text())
		with self.assertRaises(RuntimeError): make_apt_repository.make_repository(output, [], "https://example.com/apt", "dev", key, "wrong")
		subprocess.run(["gpgconf", "--homedir", str(home), "--kill", "all"], capture_output=True)

if __name__ == "__main__":
	unittest.main()
