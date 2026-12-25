# Script to build all of NVGT's dependencies with vcpkg, setting them up for NVGT builds and optionally creating redistributable archives for the dependencies.
# This only supports the triplets that we currently use as well as IOS.
# NVGT - NonVisual Gaming Toolkit (https://nvgt.dev)
# Copyright (c) 2022-2025 Sam Tupy
# license: zlib
import os
import hashlib
import json
import platform
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import time
import urllib.request

vcpkg_path = Path(__file__, "..", "bin", "vcpkg" if sys.platform != "win32" else "vcpkg.exe").resolve()
vcpkg_installed_path = Path(__file__, "..", "vcpkg_installed").resolve()
repo_path = Path(__file__).parents[1]
GITHUB_PATCH_RE = re.compile(r'URLS\s+"?(https://github\.com/[^/\s]+/[^/\s]+/commit/[0-9a-f]+\.patch[^"\s]*)"?\s+FILENAME\s+"?([^"\s]+)"?')

def prefetch_github_downloads():
	"""Some ports download from GitHub in ways that fail constantly on shared CI runners: pcre2 queries api.github.com, which only allows 60 unauthenticated requests per hour per IP, and the commit .patch URLs used by ports such as fmt intermittently return 503 while GitHub generates the patch, which outlasts vcpkg's quick retries. If a GITHUB_TOKEN is available, fetch those files into vcpkg's downloads directory with it first, retrying with a backoff. The curl user agent makes GitHub return exactly the bytes vcpkg's own curl download gets, so the ports' pinned SHA512s still match and vcpkg skips its own download."""
	token = os.environ.get("GITHUB_TOKEN")
	if not token: return
	downloads = Path(os.environ.get("VCPKG_DOWNLOADS", vcpkg_path.parent / "downloads"))
	downloads.mkdir(parents=True, exist_ok=True)
	pcre2_version = json.loads((vcpkg_path.parent / "ports" / "pcre2" / "vcpkg.json").read_text())["version"]
	files = [(f"https://api.github.com/repos/PCRE2Project/pcre2/contents/deps/sljit?ref=pcre2-{pcre2_version}", f"pcre2-pcre2-{pcre2_version}-sljit-gitlink.json")]
	for port in ["fmt"]: files += GITHUB_PATCH_RE.findall((vcpkg_path.parent / "ports" / port / "portfile.cmake").read_text())
	for url, filename in files:
		if (downloads / filename).exists(): continue
		for attempt in range(5):
			try:
				with urllib.request.urlopen(urllib.request.Request(url, headers = {"Authorization": f"Bearer {token}", "User-Agent": "curl", "Accept": "*/*"})) as r: (downloads / filename).write_bytes(r.read())
				break
			except Exception as e:
				print(f"warning: could not prefetch {url}: {e}")
				time.sleep(15 * (attempt + 1))
def bootstrap_vcpkg():
	if vcpkg_path.exists() and vcpkg_path.is_file():
		return
	if sys.platform == "win32":
		subprocess.check_output(vcpkg_path.parent / "bootstrap-vcpkg.bat")
	else:
		subprocess.check_output(vcpkg_path.parent / "bootstrap-vcpkg.sh")
def build(triplet = "", do_archive = False, out_dir = ""):
	if not triplet:
		# Try to determine, logic probably could be improved
		if sys.platform == "win32":
			machine = platform.machine().lower()
			triplet = "arm64-windows" if machine in ("arm64", "aarch64") else "x64-windows"
		elif sys.platform == "darwin": triplet = "arm64-osx"
		elif sys.platform == "linux":
                    if(os.uname().machine.__contains__("x86")):
                        triplet = "x64-linux"
                    elif(os.uname().machine.__contains__("aarch64")):
                        triplet = "arm64-linux"
		else: sys.exit("unable to determine platform, please pass a triplet explicitly.")
	bootstrap_vcpkg()
	if os.environ.get("VCPKG_DEFAULT_BINARY_CACHE"): Path(os.environ["VCPKG_DEFAULT_BINARY_CACHE"]).mkdir(parents=True, exist_ok=True) # vcpkg refuses to run if this directory doesn't exist, and CI points it somewhere that is only populated on a cache hit.
	prefetch_github_downloads()
	try: subprocess.run([vcpkg_path, "install", "--triplet", triplet, "--x-manifest-root", vcpkg_path.parents[1]], check=True)
	except subprocess.CalledProcessError as cpe: sys.exit(f"Building packages for {triplet} failed with error code {cpe.returncode}.")
	dev_basename = ""
	if triplet == "arm64-windows": dev_basename = "windev_arm64"
	elif "-windows" in triplet: dev_basename = "windev"
	elif "-osx" in triplet: dev_basename = "macosdev"
	elif triplet == "arm64-linux": dev_basename = "lindev_arm64"
	elif "-linux" in triplet: dev_basename = "lindev"
	elif "-android" in triplet: dev_basename = "droidev"
	elif "-ios" in triplet: dev_basename = "iosdev"
	if not out_dir: out_dir = repo_path / dev_basename
	else: out_dir = Path(out_dir)
	out_dir.mkdir(parents=True, exist_ok=True)
	if (vcpkg_installed_path / triplet / "bin").exists(): shutil.copytree(vcpkg_installed_path / triplet / "bin", out_dir / "bin", dirs_exist_ok = True)
	if (vcpkg_installed_path / triplet / "debug" / "bin").exists(): shutil.copytree(vcpkg_installed_path / triplet / "debug" / "bin", out_dir / "debug" / "bin", dirs_exist_ok = True)
	shutil.copytree(vcpkg_installed_path / triplet / "debug" / "lib", out_dir / "debug" / "lib", dirs_exist_ok = True)
	shutil.copytree(vcpkg_installed_path / triplet / "include", out_dir / "include", dirs_exist_ok = True)
	shutil.copytree(vcpkg_installed_path / triplet / "lib", out_dir / "lib", dirs_exist_ok = True)
	fix_debug(out_dir)
	if triplet == "arm64-osx": macos_fat_binaries(out_dir)
	elif triplet.endswith("-windows"): windows_lib_rename(out_dir)
	if triplet.endswith("osx") or triplet.endswith("linux"): remove_duplicates(out_dir)
	try:
		shutil.rmtree(out_dir / "lib" / "cmake")
		shutil.rmtree(out_dir / "lib" / "pkgconfig")
		shutil.rmtree(out_dir / "debug" / "lib" / "cmake")
		shutil.rmtree(out_dir / "debug" / "lib" / "pkgconfig")
	except FileNotFoundError: pass
	if do_archive:
		shutil.make_archive(out_dir, format = "zip", root_dir = out_dir)
		with out_dir.with_suffix(".zip").open("rb") as f, out_dir.with_suffix(".zip.blake2b").open("w") as hf:
			h = hashlib.blake2b()
			h.update(f.read())
			hf.write(h.hexdigest())
def macos_fat_binaries(out_dir):
	"""We must manually build Angelscript, Steam Audio, libffi and openssl for x64 as well and then run lipo on both of our builds to create universal binaries for them. This is meant to be run after the macosdev directory is created. We basically need to do this for libraries that contain assembly instructions, because the Clang fat builds of such libraries either fail or break down when running NVGT."""
	try: subprocess.check_output([vcpkg_path, "install", "--classic", "--triplet", "x64-osx", "--overlay-ports=" + str(Path(__file__).parent / "ports"), "--overlay-triplets=" + str(Path(__file__).parent / "triplets"), "angelscript", "angelscript-nc", "libffi", "openssl", "steam-audio"])
	except subprocess.CalledProcessError as cpe: sys.exit(f"Building angelscript libffi and openssl for x64-osx failed with error code {cpe.returncode}.\n{cpe.output.decode()}")
	for f in ["libangelscript.a", "libangelscript_nc.a", "libcrypto.a", "libffi.a", "libphonon.a", "libssl.a"]:
		(out_dir / "debug" / "lib" / f).unlink()
		(out_dir / "lib" / f).unlink()
		subprocess.check_output(["lipo", "-create", vcpkg_path.parent / "installed" / "x64-osx" / "debug" / "lib" / f, vcpkg_installed_path / "arm64-osx" / "debug" / "lib" / f, "-output", out_dir / "debug" / "lib" / f])
		subprocess.check_output(["lipo", "-create", vcpkg_path.parent / "installed" / "x64-osx" / "lib" / f, vcpkg_installed_path / "arm64-osx" / "lib" / f, "-output", out_dir / "lib" / f])
def fix_debug(out_dir):
	"""Several debug libraries frustratingly have different filenames to their release counterparts, which just makes build scripts more complicated. We'll just fix it here. Usually a d is just tacked on to the end of the filename which we'll get rid of as well as a hifen that sometimes appears."""
	excludes = ["zstd"]
	for f in (out_dir / "debug" / "lib").iterdir():
		if not f.stem.lower().endswith("d"): continue
		exclude = f.stem if not f.stem.startswith("lib") else f.stem[3:]
		if exclude in excludes: continue
		count = 1 if not f.stem.lower().endswith("-d") else 2
		f.replace(f.with_stem(f.stem[:-count]))
def windows_lib_rename(out_dir):
	"""Sometimes windows libraries get built with annoying names that complicate build scripts. We have to handle them somewhere, may as well be here."""
	renames = [
		("libcrypto", "crypto"),
		("libcurl", "curl"),
		("libexpatMT", "expat"),
		("libexpatdMT", "expat"),
		("libssl", "ssl"),
		("pocoCryptomt", "pocoCrypto"),
		("pocoEncodingsmt", "pocoEncodings"),
		("pocoFoundationmt", "pocoFoundation"),
		("pocoJSONmt", "pocoJSON"),
		("pocoJWTmt", "pocoJWT"),
		("pocoMongoDBmt", "pocoMongoDB"),
		("pocoNetmt", "pocoNet"),
		("pocoNetSSLmt", "pocoNetSSL"),
		("pocoNetSSLWinmt", "pocoNetSSLWin"),
		("pocoPrometheusmt", "pocoPrometheus"),
		("pocoRedismt", "pocoRedis"),
		("pocoSevenZipmt", "pocoSevenZip"),
		("pocoUtilmt", "pocoUtil"),
		("pocoXMLmt", "pocoXML"),
		("pocoZipmt", "pocoZip"),
		("SDL3-static", "SDL3"),
		("SDL3_image-static", "SDL3_image"),
		("SDL3_ttf-static", "SDL3_ttf"),
		("utf8proc_static", "utf8proc"),
		("zlib", "z")
	] # end renames list
	for lib in ["debug/lib", "lib"]:
		for r in renames:
			if (out_dir / lib / (r[0] + ".lib")).exists(): (out_dir / lib / (r[0] + ".lib")).replace(out_dir / lib / (r[1] + ".lib"))
def set_elf_soname(path, name):
	"""Shorten the name that a Linux library gives itself, such as libgit2.so.1.9. Programs linked to it ask for that name rather than for the one of the file, so they wouldn't find the file we ship. The new name must be the beginning of the old one, which is then just cut off in the string table."""
	data = bytearray(path.read_bytes())
	if data[:6] != b"\x7fELF\x02\x01": raise ValueError(f"{path} is not a 64 bit little endian ELF file")
	header_offset, header_size, header_count = struct.unpack_from("<Q", data, 32)[0], *struct.unpack_from("<HH", data, 54)
	segments = [struct.unpack_from("<IIQQQQ", data, header_offset + header_size * i) for i in range(header_count)] # type, flags, offset, address, physical address, size
	entries = {}
	dynamic = next(s for s in segments if s[0] == 2)
	for position in range(dynamic[2], dynamic[2] + dynamic[5], 16):
		tag, value = struct.unpack_from("<QQ", data, position)
		if tag == 0: break
		if tag in (5, 14): entries[tag] = value # DT_STRTAB, DT_SONAME
	if 14 not in entries: return
	strings = next(entries[5] - s[3] + s[2] for s in segments if s[0] == 1 and s[3] <= entries[5] < s[3] + s[5])
	start = strings + entries[14]
	old = bytes(data[start:data.index(0, start)])
	if not old.startswith(name.encode()): raise ValueError(f"{path} is called {old.decode()}, which doesn't begin with {name}")
	data[start:start + len(old)] = name.encode().ljust(len(old), b"\0")
	path.write_bytes(data)
def remove_duplicates(out_dir):
	"""A couple libraries on Linux and MacOS might have created duplicate versions of themselves because of symlinks, lets get rid of them. We'll also make the libraries call themselves by the names of the files that remain."""
	for lib in ["libarchive", "libgit2"]:
		for libdir in ["debug/lib", "lib"]:
			versions = list((out_dir / libdir).glob(lib + "*"))
			if len(versions) < 1: continue
			versions.sort(key = lambda v: len(v.name))
			for v in versions[1:]: v.unlink()
			if sys.platform == "darwin": subprocess.check_output(["install_name_tool", "-id", f"@rpath/{versions[0].name}", str(versions[0])])
			elif versions[0].suffix == ".so": set_elf_soname(versions[0], versions[0].name)

if __name__ == "__main__":
	triplets = []
	do_archive = False
	if len(sys.argv) > 1:
		for arg in sys.argv[1:]:
			if arg == "--archive": do_archive = True
			else: triplets.append(arg)
	if len(triplets) < 1: triplets.append("")
	for t in triplets: build(t, do_archive)
