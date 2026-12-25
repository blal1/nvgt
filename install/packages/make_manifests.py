"""Makes the manifests for winget and Scoop and the cask for Homebrew from the files of a release. Nothing is submitted anywhere."""

import argparse
import json
import re
from pathlib import Path

from common import read_version, sha256, write_text

WINGET_SCHEMA = "1.28.0"
HOMEPAGE = "https://nvgt.dev"
SUMMARY = "Toolkit for making audio games with AngelScript"
DESCRIPTION = "The NonVisual Gaming Toolkit (NVGT) runs games written in AngelScript and compiles them into programs for Windows, macOS, Linux, Android and iOS. It is made for games that are played by ear, and contains sound, speech, input, networking and many other functions."

class release:
	def __init__(self, directories, version, file_version, repository_url, tag):
		self.version, self.file_version, self.repository_url, self.tag = version, file_version, repository_url.rstrip("/"), tag
		self.numbers = version.partition("-")[0]
		# Package managers can only look for newer versions by themselves if the tag tells the version.
		self.versioned = version == self.numbers and tag.removeprefix("v") == version
		self.files = {}
		for directory in directories:
			for path in Path(directory).rglob("*"):
				if path.is_file(): self.files.setdefault(path.name.lower(), path)
	def find(self, suffix):
		"""Returns the URL and the hash of a file of the release, or None if it isn't there."""
		path = self.files.get(f"nvgt_{self.file_version}{suffix}".lower())
		return (f"{self.repository_url}/releases/download/{self.tag}/{path.name}", sha256(path)) if path else None

def yaml_document(kind, fields):
	# JSON strings are valid in YAML too, and quoting all of them avoids surprises with versions and the like.
	def value(v): return str(v).lower() if isinstance(v, bool) else json.dumps(v, ensure_ascii=False)
	lines = [f"# yaml-language-server: $schema=https://aka.ms/winget-manifest.{kind}.{WINGET_SCHEMA}.schema.json", ""]
	for name, content in fields:
		if not isinstance(content, list):
			lines.append(f"{name}: {value(content)}")
			continue
		lines.append(f"{name}:")
		for item in content:
			if isinstance(item, dict): lines += [f"{'- ' if i == 0 else '  '}{k}: {value(v)}" for i, (k, v) in enumerate(item.items())]
			else: lines.append(f"- {value(item)}")
	return "\n".join(lines + [f"ManifestType: \"{kind}\"", f"ManifestVersion: \"{WINGET_SCHEMA}\"", ""])

def make_winget(r, output, identifier, publisher):
	installers = [(architecture, found) for architecture, suffix in [("x64", ".exe"), ("arm64", "_arm64.exe")] if (found := r.find(suffix))]
	if not installers: return False
	if not re.fullmatch(r"[^.\s\\/:*?\"<>|]{1,32}(\.[^.\s\\/:*?\"<>|]{1,32}){1,7}", identifier): raise ValueError(f"{identifier} is not a valid identifier for winget")
	directory = Path(output) / "winget" / "manifests" / identifier[0].lower() / Path(*identifier.split(".")) / r.version
	common = [("PackageIdentifier", identifier), ("PackageVersion", r.version)]
	write_text(directory / f"{identifier}.yaml", yaml_document("version", common + [("DefaultLocale", "en-US")]))
	# These describe what install/nvgt.iss makes. Inno Setup adds _is1 to AppName, and the version in the list of installed programs has no suffix.
	program = {"ProductCode": "NVGT_is1"}
	if r.numbers != r.version: program = {"DisplayVersion": r.numbers, **program}
	write_text(directory / f"{identifier}.installer.yaml", yaml_document("installer", common + [("InstallerType", "inno"), ("Scope", "machine"), ("InstallModes", ["interactive", "silent", "silentWithProgress"]), ("UpgradeBehavior", "install"), ("ElevationRequirement", "elevatesSelf"), ("Commands", ["nvgt"]), ("FileExtensions", ["nvgt"]), ("AppsAndFeaturesEntries", [program]), ("Installers", [{"Architecture": architecture, "InstallerUrl": url, "InstallerSha256": digest.upper()} for architecture, (url, digest) in installers])]))
	write_text(directory / f"{identifier}.locale.en-US.yaml", yaml_document("defaultLocale", common + [("PackageLocale", "en-US"), ("Publisher", publisher), ("PackageName", "NVGT"), ("PackageUrl", HOMEPAGE), ("License", "Zlib"), ("LicenseUrl", f"{r.repository_url}/blob/{r.tag}/license.md"), ("ShortDescription", SUMMARY), ("Description", DESCRIPTION), ("Moniker", "nvgt"), ("Tags", ["accessibility", "angelscript", "audiogame", "blind", "game-development", "game-engine"])]))
	return True

def make_scoop(r, output):
	architectures = {name: found for name, suffix in [("64bit", ".exe"), ("arm64", "_arm64.exe")] if (found := r.find(suffix))}
	if not architectures: return False
	manifest = {
		"version": r.version,
		"description": SUMMARY,
		"homepage": HOMEPAGE,
		"license": "Zlib",
		"architecture": {name: {"url": url, "hash": digest} for name, (url, digest) in architectures.items()},
		"innosetup": True, # Scoop extracts the installer without running it, so no administrator rights are needed.
		"bin": "nvgt.exe",
		"shortcuts": [["nvgtw.exe", "NVGT Compiler"]],
	}
	if r.versioned:
		manifest["checkver"] = {"github": r.repository_url}
		manifest["autoupdate"] = {"architecture": {name: {"url": url.replace(r.version, "$version")} for name, (url, _) in architectures.items()}}
	write_text(Path(output) / "scoop" / "nvgt.json", json.dumps(manifest, indent=4) + "\n")
	return True

def make_homebrew(r, output):
	found = r.find(".dmg")
	if not found: return False
	url, digest = found
	if r.versioned: url = url.replace(r.version, "#{version}")
	write_text(Path(output) / "homebrew" / "Casks" / "nvgt.rb", f"""cask "nvgt" do
  version "{r.version}"
  sha256 "{digest}"

  url "{url}"
  name "NVGT"
  name "NonVisual Gaming Toolkit"
  desc "{SUMMARY}"
  homepage "{HOMEPAGE}/"

  depends_on arch: :arm64
  depends_on macos: :sonoma

  app "nvgt.app"
  binary "#{{appdir}}/nvgt.app/Contents/MacOS/nvgt"
end
""")
	return True

def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("directories", nargs="+", help="where the files of the release are, including subdirectories")
	parser.add_argument("--repository-url", required=True, help="such as https://github.com/<owner>/<repository>")
	parser.add_argument("--tag", required=True, help="the tag of the release that contains the files")
	parser.add_argument("--publisher", required=True, help="the publisher that winget shows")
	parser.add_argument("--winget-id", required=True, help="the identifier of the package, as Publisher.Package")
	parser.add_argument("--version-file", default=Path(__file__).resolve().parent.parent.parent / "version")
	parser.add_argument("--output", default="manifests")
	args = parser.parse_args()
	for value in [args.repository_url, args.tag]:
		if re.search(r"[\s\"#\\]", value) or not value: parser.error(f"{value!r} can't be part of a URL")
	r = release(args.directories, *read_version(args.version_file), args.repository_url, args.tag)
	made = {"winget": make_winget(r, args.output, args.winget_id, args.publisher), "Scoop": make_scoop(r, args.output), "Homebrew": make_homebrew(r, args.output)}
	for name, done in made.items():
		if not done: print(f"Skipped {name}, its files are not there")
	if not any(made.values()): parser.exit(1, f"no files of version {r.file_version} were found\n")

if __name__ == "__main__":
	main()
