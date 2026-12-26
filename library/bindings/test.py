"""Builds and runs the tests and examples of all bindings whose tools are installed, without any sound, speech or window. Nothing is downloaded, and nothing is written beside the sources.
usage: python test.py path_to_the_library [--only csharp,rust,java,go] [--require csharp,...] [--build folder]
The exit code is 1 if a test fails, if the tools of a language in --require are missing, or if nothing could be tested.
AI-generated.
"""
import argparse
import os
import platform
import re
import shutil
import subprocess
import sys
import sysconfig
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = ".exe" if os.name == "nt" else ""


class Skip(Exception):
	"""The tools of a language are missing or unsuitable."""


def output(*command, **kwargs):
	"""What a tool prints, or an empty string if it doesn't work."""
	try:
		p = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120, **kwargs)
		return p.stdout.decode(errors="replace") if p.returncode == 0 else ""
	except (OSError, subprocess.SubprocessError):
		return ""


def architecture(text):
	return "arm64" if re.search("arm64|aarch64", text, re.I) else "x64" if re.search("x86[_-]64|amd64|x64", text, re.I) else text


def own_architecture():
	"""That of this Python, which is also the one of the library, as it can't be loaded here otherwise."""
	name = sysconfig.get_platform()
	return architecture(platform.machine() if "universal" in name else name)


def check_architecture(tool, text):
	if architecture(text) != own_architecture():
		raise Skip("%s is for %s instead of %s" % (tool, architecture(text), own_architecture()))


def run(*command, folder=HERE, **environment):
	print(">", " ".join(command), flush=True)
	subprocess.run(command, cwd=folder, env=dict(os.environ, **environment), check=True, timeout=900)


def csharp(library, build):
	versions = [int(x) for x in re.findall(r"^(\d+)\.", output("dotnet", "--list-sdks"), re.M)]
	if not versions or max(versions) < 9:
		raise Skip("no .NET SDK 9 or newer")
	check_architecture("the .NET SDK", re.search(r"RID:\s*(\S+)", output("dotnet", "--info") + "RID: unknown").group(1))
	environment = {"MSBUILDDISABLENODEREUSE": "1", "DOTNET_CLI_TELEMETRY_OPTOUT": "1", "DOTNET_NOLOGO": "1"}
	for project in ("test", "example"):
		run("dotnet", "build", project, "-c", "Release", "-p:NvgtFramework=net%d.0" % max(versions), "-p:UseSharedCompilation=false", "--artifacts-path", build, folder=os.path.join(HERE, "csharp"), **environment)
		run("dotnet", os.path.join(build, "bin", project, "release", project + ".dll"), library)


def rust(library, build):
	host = re.search(r"host: (\S+)", output("rustc", "-vV"))
	if not host or not output("cargo", "--version"):
		raise Skip("no Rust")
	check_architecture("Rust", host.group(1))
	folder, environment = os.path.join(HERE, "rust"), {"CARGO_TARGET_DIR": build, "NVGT_LIBRARY": library}
	run("cargo", "test", "--locked", "--offline", folder=folder, **environment)
	run("cargo", "run", "--locked", "--offline", "--example", "embed", folder=folder, **environment)


def java(library, build):
	folders = [value for name, value in sorted(os.environ.items(), reverse=True) if name.startswith("JAVA_HOME")]
	for tool in [os.path.join(f, "bin", "java" + EXE) for f in folders] + [os.path.join(f, "java" + EXE) for f in os.environ.get("PATH", "").split(os.pathsep)]:
		if not os.path.isfile(tool) or not os.path.isfile(os.path.join(os.path.dirname(tool), "javac" + EXE)):
			continue
		settings = output(tool, "-XshowSettings:properties", "-version")
		version, machine = re.search(r"java\.specification\.version = (\d+)\s", settings), re.search(r"os\.arch = (\S+)", settings)
		if version and machine and int(version.group(1)) >= 22 and architecture(machine.group(1)) == own_architecture():
			break
	else:
		raise Skip("no JDK 22 or newer for " + own_architecture())
	sources = [os.path.join(folder, name) for folder, _, names in os.walk(os.path.join(HERE, "java")) for name in sorted(names) if name.endswith(".java")]
	run(os.path.join(os.path.dirname(tool), "javac" + EXE), "--release", "22", "-encoding", "UTF-8", "-d", build, *sources)
	for name in ("BindingTest", "Embed"):
		run(tool, "--enable-native-access=ALL-UNNAMED", "-cp", build, name, library)


def go(library, build):
	version = re.search(r"go(\d+)\.(\d+)", output("go", "version"))
	if not version or tuple(map(int, version.groups())) < (1, 24):
		raise Skip("no Go 1.24 or newer")
	compiler, machine = output("go", "env", "CC", "GOARCH").split()[-2:]
	check_architecture("Go", machine)
	target = output(compiler, "-dumpmachine")
	if not target:
		raise Skip("no C compiler " + compiler)
	check_architecture(compiler, target)
	folder = os.path.join(HERE, "go")
	environment = {"CGO_ENABLED": "1", "GOTOOLCHAIN": "local", "GOPROXY": "off", "GOTELEMETRY": "off", "NVGT_LIBRARY": library}
	run("go", "vet", "./...", folder=folder, **environment)
	run("go", "test", "-count=1", "-v", ".", folder=folder, **environment)
	program = os.path.join(build, "example" + EXE)
	run("go", "build", "-o", program, "./example", folder=folder, **environment)
	run(program, library)


LANGUAGES = {"csharp": csharp, "rust": rust, "java": java, "go": go}


def main():
	def languages(text):
		names = text.split(",")
		if set(names) - set(LANGUAGES):
			raise argparse.ArgumentTypeError("the languages are " + ",".join(LANGUAGES))
		return names
	parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("library")
	parser.add_argument("--only", type=languages, default=list(LANGUAGES))
	parser.add_argument("--require", type=languages, default=[])
	parser.add_argument("--build", help="where to build, which makes the next run faster. Otherwise a temporary folder is used.")
	options = parser.parse_args()
	library = os.path.abspath(options.library)
	if not os.path.isfile(library):
		parser.error(library + " doesn't exist")
	build = os.path.abspath(options.build) if options.build else tempfile.mkdtemp(prefix="nvgt_bindings_")
	results = {}
	try:
		for name in options.only:
			print("\n== " + name, flush=True)
			folder = os.path.join(build, name)
			os.makedirs(folder, exist_ok=True)
			try:
				LANGUAGES[name](library, folder)
				results[name] = "ok"
			except Skip as e:
				results[name] = ("failed: " if name in options.require else "skipped: ") + str(e)
			except (OSError, subprocess.SubprocessError) as e:
				results[name] = "failed: " + str(e)
	finally:
		if not options.build:
			shutil.rmtree(build, ignore_errors=True)
	print()
	for name, result in results.items():
		print(name + ": " + result)
	if "ok" not in results.values():
		print("nothing was tested successfully")
		return 1
	return int(any(r.startswith("failed") for r in results.values()))


if __name__ == "__main__":
	sys.exit(main())
