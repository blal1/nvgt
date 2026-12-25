"""Makes or updates a repository for apt from Debian packages. The result is a directory of static files for any web server. Needs gpg, and the private key in the environment variable APT_SIGNING_KEY."""

import argparse
import gzip
import io
import lzma
import os
import re
import shutil
import subprocess
import tarfile
import tempfile
from email.utils import formatdate
from pathlib import Path

from common import sha256, write_text

def read_control(deb):
	"""Returns the control file of a package as text."""
	with open(deb, "rb") as f:
		if f.read(8) != b"!<arch>\n": raise ValueError(f"{deb} is not a Debian package")
		while header := f.read(60):
			name, size = header[:16].decode("ascii").strip().rstrip("/"), int(header[48:58])
			if name.startswith("control.tar"):
				data = f.read(size)
				if name.endswith(".xz"): data = lzma.decompress(data)
				elif name.endswith(".gz"): data = gzip.decompress(data)
				elif name != "control.tar": raise ValueError(f"{deb} uses a compression that isn't supported ({name})")
				with tarfile.open(fileobj=io.BytesIO(data)) as tar:
					member = next(m for m in tar if m.name.removeprefix("./") == "control")
					return tar.extractfile(member).read().decode("utf-8").strip() + "\n"
			f.seek(size + size % 2, 1)
	raise ValueError(f"{deb} contains no control file")

def field(control, name):
	match = re.search(rf"^{name}: *(.+)$", control, re.MULTILINE)
	if not match: raise ValueError(f"a package has no field {name}")
	return match[1].strip()

class signer:
	"""Signs with a key that is only imported into a temporary directory, rather than into the keyring of the user."""
	def __init__(self, key, passphrase):
		self.passphrase = passphrase
		self.home = tempfile.TemporaryDirectory(prefix="nvgt_apt_", ignore_cleanup_errors=True)
		os.chmod(self.home.name, 0o700)
		try:
			self.run("--import", input=key.encode("utf-8"))
			keys = [l.split(":")[9] for l in self.run("--with-colons", "--list-secret-keys").decode("utf-8").splitlines() if l.startswith("fpr:")]
			if not keys: raise ValueError("APT_SIGNING_KEY contains no private key")
			self.key = keys[0]
		except BaseException:
			self.close()
			raise
	def run(self, *args, input=None):
		result = subprocess.run(["gpg", "--homedir", self.home.name, "--batch", "--yes", "--no-tty", *args], input=input, capture_output=True)
		if result.returncode: raise RuntimeError(f"gpg failed: {result.stderr.decode('utf-8', 'replace').strip()}")
		return result.stdout
	def sign(self, mode, path, output):
		self.run("--pinentry-mode", "loopback", "--passphrase-fd", "0", "--local-user", self.key, "--digest-algo", "SHA512", "--output", str(output), mode, str(path), input=self.passphrase.encode("utf-8") + b"\n")
	def export(self):
		return self.run("--export", self.key)
	def close(self):
		subprocess.run(["gpgconf", "--homedir", self.home.name, "--kill", "all"], capture_output=True)
		self.home.cleanup()

def make_repository(output, packages, url, suite, key, passphrase, origin="NVGT", component="main"):
	output = Path(output)
	signing = signer(key, passphrase) # First, so that nothing is changed if the key doesn't work.
	try:
		for package in packages:
			control = read_control(package)
			name = field(control, "Package")
			target = output / "pool" / suite / component / name[0] / name / f"{name}_{field(control, 'Version')}_{field(control, 'Architecture')}.deb"
			target.parent.mkdir(parents=True, exist_ok=True)
			if Path(package).resolve() != target.resolve(): shutil.copyfile(package, target)
		indexes = {}
		for package in sorted((output / "pool" / suite / component).rglob("*.deb")):
			control = read_control(package)
			entry = f"{control}Filename: {package.relative_to(output).as_posix()}\nSize: {package.stat().st_size}\nSHA256: {sha256(package)}\n"
			indexes.setdefault(field(control, "Architecture"), []).append(entry)
		if not indexes: raise ValueError("there are no packages")
		dist = output / "dists" / suite
		files = []
		for architecture, entries in sorted(indexes.items()):
			path = dist / component / f"binary-{architecture}" / "Packages"
			write_text(path, "\n".join(entries))
			compressed = path.with_name("Packages.gz")
			compressed.write_bytes(gzip.compress(path.read_bytes(), 9, mtime=0))
			files += [path, compressed]
		release = [("Origin", origin), ("Label", origin), ("Suite", suite), ("Codename", suite), ("Date", formatdate(usegmt=True)), ("Architectures", " ".join(sorted(indexes))), ("Components", component), ("Description", "NonVisual Gaming Toolkit")]
		text = "".join(f"{name}: {value}\n" for name, value in release) + "SHA256:\n"
		for path in files: text += f" {sha256(path)} {path.stat().st_size} {path.relative_to(dist).as_posix()}\n"
		write_text(dist / "Release", text)
		signing.sign("--clearsign", dist / "Release", dist / "InRelease")
		signing.sign("--detach-sign", dist / "Release", dist / "Release.gpg")
		(output / "nvgt.gpg").write_bytes(signing.export())
		write_text(output / f"nvgt-{suite}.sources", f"Types: deb\nURIs: {url}\nSuites: {suite}\nComponents: {component}\nSigned-By: /etc/apt/keyrings/nvgt.gpg\n")
	finally:
		signing.close()

def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("packages", nargs="*", help="packages to add; without any, the indexes are only made again")
	parser.add_argument("--url", required=True, help="the address at which the directory will be available")
	parser.add_argument("--suite", default="stable", help="for example stable or dev, so that users can choose")
	parser.add_argument("--output", default="apt", help="the directory of the repository, which can already contain one")
	args = parser.parse_args()
	key = os.environ.get("APT_SIGNING_KEY", "")
	if not key: parser.error("the environment variable APT_SIGNING_KEY must contain a private key, as printed by gpg --armor --export-secret-keys")
	if not re.fullmatch(r"[a-z0-9][a-z0-9.-]*", args.suite): parser.error("a suite can only contain lowercase letters, digits, periods and hyphens")
	if not re.fullmatch(r"https?://\S+", args.url): parser.error("the URL must begin with https:// or http://")
	make_repository(args.output, args.packages, args.url, args.suite, key, os.environ.get("APT_SIGNING_PASSPHRASE", ""))

if __name__ == "__main__":
	main()
