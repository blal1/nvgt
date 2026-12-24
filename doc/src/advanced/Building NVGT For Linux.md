# Building NVGT for linux
You only need to build NVGT if you want to change the engine or use changes that haven't been released yet. To make games, download it from [nvgt.dev](https://nvgt.dev) instead.

## Building with the build_linux.sh script
The repository contains a script, build/build_linux.sh, which installs the required packages with apt and then builds NVGT. It works on Debian, Ubuntu and similar distributions, and asks for your password because it uses sudo. It's also used to make the official releases.

If you have already cloned the repository, run it from its root with the argument `ci`:

```bash
bash build/build_linux.sh ci
```

Without `ci`, the script first clones NVGT to a directory called nvgt inside the current directory, and builds it there. In this way you can download only the script and run it:

```bash
bash build_linux.sh
```

## Building by hand
On Debian and Ubuntu, install the tools and libraries first. For other distributions, find the corresponding packages.

```bash
sudo apt install -y git build-essential cmake ninja-build libtool libsystemd-dev libasound2-dev libx11-dev libgtk-4-dev libglib2.0-dev libspeechd-dev libudev-dev linux-libc-dev libxrandr-dev pkg-config zip
git clone https://github.com/samtupy/nvgt
cd nvgt
cmake --preset linux
cmake --build --preset linux
```

The results are in the release directory: the program nvgt, plugins and other libraries in lib, and stubs in stub. Use the preset `linux-debug` for a debug build. The options described in Building NVGT for Windows, such as `-DNVGT_STUBS=OFF`, work here too.

The repository contains the additional plugins, includes and samples in the extra directory, which used to be a separate repository, [nvgt_extra](https://github.com/samtupy/nvgt_extra).


## Dependencies
When it configures the build, CMake downloads NVGT's prebuilt dependencies from https://nvgt.dev/lindev.zip and extracts them to a directory called lindev in the root of the repository. It updates them when there is a newer version. Use `-DNVGT_DEPS=unmanaged` to leave the directory alone, or `-DNVGT_DEPS_PATH=<path>` to use another one.

To build the dependencies yourself, which takes a long time and several gigabytes of disk space, you need Python and the vcpkg submodule. This is the only submodule of the repository, and nothing else needs it:

```bash
git submodule update --init
cmake --preset linux -DNVGT_DEPS=build
```

Afterwards configure once more with `-DNVGT_DEPS=unmanaged`, so that they aren't built again. The readme.md in the vcpkg directory contains more information.

## Building on ARM64
On an ARM64 (aarch64) machine the same `linux` preset makes ARM64 builds. The stubs are then called nvgt_linux_arm64.bin and nvgt_linux_arm64_nc.bin, the dependencies are in a directory called lindev_arm64, and scripts are compiled for it with `-plinux_arm64`. If CMake can't download dependencies for ARM64, build them yourself. On Ubuntu:

```bash
sudo apt install -y git curl unzip tar cmake ninja-build python3 build-essential libtool mesa-common-dev libxext-dev libxcursor-dev ladspa-sdk libxcomposite-dev libsystemd-dev libasound2-dev autoconf libxxf86vm-dev libgl1-mesa-dev libxinerama-dev libx11-dev libltdl-dev libgtk-4-dev libglib2.0-dev libspeechd-dev libudev-dev linux-libc-dev libxrandr-dev libxrender-dev libwayland-dev pkg-config xorg-dev libglu1-mesa-dev libxft-dev libgsasl-dev clang g++-12 python3-jinja2 zip autoconf-archive automake
git clone --recurse-submodules https://github.com/samtupy/nvgt
cd nvgt
cmake --preset linux -DNVGT_DEPS=build
cmake --build --preset linux
```

Once built, configure again with `-DNVGT_DEPS=unmanaged`.

If you only need a runtime without plugins, for example for a game server that never plays audio, add `-DNVGT_PLUGINS=OFF` when configuring. Steam Audio, BASS and Redis are only used by plugins, so nothing that is built then links with them. To compile a game for ARM64 Linux from another computer, copy the 2 stubs into the stub directory of the NVGT installation there.
