# Building NVGT for Windows
You only need to build NVGT if you want to change the engine itself, contribute to it, or use changes that haven't been released yet. To make games, download the installer from [nvgt.dev](https://nvgt.dev) instead.

## Prerequisites
* Visual Studio 2022 or later with the workload Desktop development with C++, or the Visual Studio Build Tools with the same workload. Its component C++ CMake tools for Windows contains CMake and Ninja. CMake 3.22 or later is required.
* Git, from [git-scm.com](https://git-scm.com).

Python is only needed to build the dependencies or this documentation yourself.

All commands below must be typed in a Visual Studio developer prompt for x64, which you find in the Start menu as x64 Native Tools Command Prompt. In an ordinary terminal the compiler isn't found. To check, type these commands. Each one should print a version:

```
cl
cmake --version
ninja --version
git --version
```

## Cloning the repository
```
git clone https://github.com/samtupy/nvgt.git
cd nvgt
```

The repository contains everything that belongs to NVGT, including the additional plugins, includes and samples in the extra directory. These used to be in a separate repository, [nvgt_extra](https://github.com/samtupy/nvgt_extra), which was included as a submodule. If your copy of NVGT is from that time, see Troubleshooting.

The only submodule left is vcpkg/bin. You need it only to build the dependencies yourself, as described below.

## Building
```
cmake --preset windows
cmake --build --preset windows
```

The first command prepares the build. It also downloads NVGT's prebuilt dependencies from https://nvgt.dev/windev.zip and extracts them to a directory called windev in the root of the repository, or updates them if there is a newer version. The second command compiles everything.

There are 4 presets for Windows:

* windows: release build for x64.
* windows-debug: debug build for x64, without optimization and with debugging information.
* windows-arm64 and windows-arm64-debug: the same for ARM64. Their dependencies are in windev_arm64. They need the ARM64 compiler, so use the x64_arm64 Cross Tools Command Prompt instead of the one for x64.

## Build output
Temporary files are kept in a directory for each preset, such as build/windows. The results are copied to the release directory, so release contains whatever you have built last:

* nvgt.exe: NVGT as a console program.
* nvgtw.exe: NVGT without a console.
* nvgt_shell.dll: the extension for the context menu of File Explorer.
* lib: the plugins and other shared libraries.
* stub: the stubs that games are compiled with.
* include: the scripts that games can include. They are part of the repository.

build/windows also contains compile_commands.json, which code editors use to understand the project.

## Build options
Options are given to the first command and are remembered for that build directory:

```
cmake --preset windows -DNVGT_STUBS=OFF
```

* NVGT_STUBS, default ON: build the stubs. Without them the build is faster, but you can only compile games with stubs that are already there.
* NVGT_PLUGINS, default ON: build the plugins.
* `NVGT_PLUGIN_<NAME>`: build a particular plugin, for example `-DNVGT_PLUGIN_CURL=OFF`. The name is that of the plugin's directory in capitals.
* NVGT_SHARED_PLUGINS, default ON: build the plugins as shared libraries. If it's off, they are built only for linking into NVGT.
* NVGT_STATIC_PLUGINS: plugins to link into NVGT itself, separated by semicolons. Put quotes around the whole option: `"-DNVGT_STATIC_PLUGINS=sqlite;unicode"`.
* NVGT_UPX, default OFF: also make stubs compressed with UPX, which must be installed.
* NVGT_COPY_LIBS, default ON: copy the shared libraries from the dependencies to release/lib.
* NVGT_USER, default ON: use the files in the user directory, see Plugin Creation.
* NVGT_STUB_OBFUSCATION, default OFF: obfuscate some of the texts with which NVGT registers its functions in the stubs, which can make the stubs larger.
* NVGT_LIBRARY, default OFF: also build nvgt.dll, see Using NVGT from Other Languages.
* NVGT_WARNINGS and NVGT_WARNINGS_AS_ERRORS, default OFF: show compiler warnings, or stop because of them.
* NVGT_DEPS, default download: where the dependencies come from, see below.
* NVGT_DEPS_PATH: the directory of the dependencies, if it isn't the usual one.

To see all of them with their descriptions and current values, type:

```
cmake -LH build/windows
```

## Running the tests
```
release\nvgt.exe test\tests.nvgt -- -n
```

-n continues after a failed test instead of stopping. Slow tests are skipped unless you add -l3, and -t runs only the given ones, for example `-tbase64`. Use -h to list the options.

## Installing
```
cmake --install build/windows
```

This copies NVGT to C:/nvgt. Add `--prefix` and a path to install it elsewhere.

## Dependencies

### Building them yourself
This is only necessary if you want to change a dependency. It takes a long time and several gigabytes of disk space. It requires Python and the vcpkg submodule:

```
git submodule update --init
cmake --preset windows -DNVGT_DEPS=build
```

The directory vcpkg contains a readme.md with more information. Afterwards configure once more with `-DNVGT_DEPS=unmanaged`, so that the dependencies aren't built again every time.

### Using existing ones
`-DNVGT_DEPS=unmanaged` uses the dependencies that are in place without looking for updates, which also makes it possible to configure without an internet connection. `-DNVGT_DEPS_PATH=<path>` uses a directory somewhere else.

## Troubleshooting

### cl is not recognized
You aren't in a Visual Studio developer prompt. See Prerequisites.

### CMake can't find Ninja
Install the component C++ CMake tools for Windows in the Visual Studio Installer, or install Ninja yourself and add it to your PATH.

### The dependencies can't be downloaded
Download https://nvgt.dev/windev.zip yourself and extract it to a directory called windev in the root of the repository, so that windev contains the directories include and lib.

### Problems with the extra directory after an update
If you cloned NVGT when extra was still a submodule, git may refuse to update because the files in extra would be overwritten. If you have changes of your own in extra, save them somewhere else first. The simplest solution is then to clone NVGT again into a new directory.

### The build fails after an update
Configure from the beginning:

```
cmake --preset windows --fresh
cmake --build --preset windows
```

--fresh needs CMake 3.24 or later. With an older version, delete the build/windows directory instead.

## Working on NVGT
A build after a change compiles only what is affected, so usually `cmake --build --preset windows` is all you need. While you work on the engine, `-DNVGT_STUBS=OFF` saves time. Switch the stubs on again before you compile a game, since otherwise it uses the old ones.

Plugins are in plugin and extra/plugin/integrated. To add one, see Plugin Creation.
