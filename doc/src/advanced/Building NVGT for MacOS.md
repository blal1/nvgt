# Building NVGT for MacOS
You only need to build NVGT if you want to change the engine or use changes that haven't been released yet. To make games, download it from [nvgt.dev](https://nvgt.dev) instead.

## Building with the build_macos.sh script
The repository contains a script, build/build_macos.sh, which installs the required tools with Homebrew and then builds NVGT and the iOS stubs. It needs Homebrew and Xcode. It's also used to make the official releases.

If you have already cloned the repository, run it from its root with the argument `ci`:

```bash
bash build/build_macos.sh ci
```

Without `ci`, the script first clones NVGT to a directory called nvgt inside the current directory, and builds it there. In this way you can download only the script and run it:

```bash
bash build_macos.sh
```

## Building by hand
Install the Xcode command line tools and [Homebrew](https://brew.sh). Then type:

```bash
xcode-select --install
brew install autoconf automake libtool cmake ninja
git clone https://github.com/samtupy/nvgt
cd nvgt
cmake --preset macos
cmake --build --preset macos
```

The results are in the release directory: the program nvgt, plugins and other libraries in lib, and stubs in stub. They contain code for both Apple silicon and Intel processors. Use the preset `macos-debug` for a debug build. The options described in Building NVGT for Windows, such as `-DNVGT_STUBS=OFF`, work here too.

### iOS stubs
To compile games for iOS you need the iOS stubs, which can only be built on a Mac with Xcode:

```bash
cmake --preset ios
cmake --build --preset ios
```


## Dependencies
When it configures the build, CMake downloads NVGT's prebuilt dependencies from https://nvgt.dev/macosdev.zip and extracts them to a directory called macosdev in the root of the repository. It updates them when there is a newer version. Use `-DNVGT_DEPS=unmanaged` to leave the directory alone, or `-DNVGT_DEPS_PATH=<path>` to use another one.

To build the dependencies yourself, which takes a long time and several gigabytes of disk space, you need Python and the vcpkg submodule. This is the only submodule of the repository, and nothing else needs it:

```bash
git submodule update --init
cmake --preset macos -DNVGT_DEPS=build
```

Afterwards configure once more with `-DNVGT_DEPS=unmanaged`, so that they aren't built again. The readme.md in the vcpkg directory contains more information.
