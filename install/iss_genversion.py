# Create a .ish file containing NVGT version information and other constants retrieved from ../version

import os

with open("../version", "r") as vf:
	ver_string = vf.read().rstrip()
	ver_filename_string = ver_string.replace("-", "_")
	if ver_filename_string.endswith("_stable"): ver_filename_string = ver_filename_string [:-7]
	ver = ver_string.split("-")[0]
	f = open("nvgt_version.ish", "w")
	f.write("; This is an automatically generated header containing version constants.\n\n")
	f.write(f"#define NVGTVer \"{ver}\"\n")
	f.write(f"#define NVGTVerString \"{ver_string}\"\n")
	f.write(f"#define NVGTVerFilenameString \"{ver_filename_string}\"\n")
	if os.path.isfile(os.path.join("..", "release", "stub", "nvgt_android.bin")): f.write("#define have_android_stubs\n#define have_full_android_stubs\n")
	if os.path.isfile(os.path.join("..", "release", "stub", "nvgt_linux.bin")): f.write("#define have_linux_stubs\n")
	if os.path.isfile(os.path.join("..", "release", "stub", "nvgt_mac.bin")): f.write("#define have_macos_stubs\n")
	if os.path.isfile(os.path.join("..", "release", "stub", "nvgt_ios.bin")): f.write("#define have_ios_stubs\n")
	if os.path.isfile(os.path.join("..", "release", "stub", "nvgt_windows.bin")): f.write("#define have_windows_stubs\n")
	if os.path.isfile(os.path.join("..", "release", "stub", "nvgt_windows_arm64.bin")): f.write("#define have_windows_arm64_stubs\n")
	if os.path.isdir(os.path.join("..", "release", "lib_windows_arm64")): f.write("#define have_windows_arm64_libs\n")
	if os.path.isdir(os.path.join("..", "release", "lib_windows")): f.write("#define have_windows_x64_libs\n")
	if os.environ.get("NVGT_INSTALLER_ARCH", "").lower() == "arm64": f.write("#define nvgt_arch_arm64\n")
	if os.path.isfile(os.path.join("..", "release", "nvgt_shell.dll")): f.write("#define have_win11_shell\n")
	if os.path.isfile(os.path.join("..", "release", "nvgt_shell.msix")): f.write("#define have_win11_msix\n")
	if os.path.isfile(os.path.join("..", "doc", "nvgt.chm")): f.write("#define have_docs\n")
	f.close()
