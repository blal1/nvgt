# Building NVGT for Windows

This guide explains how to build NVGT from source on Windows. Building from source allows you to customize NVGT, contribute to its development, or use the latest features before they're released.

## Prerequisites

Before you begin, ensure you have the following installed:

### Required Software

1. **Visual Studio 2022 or later** with the "Desktop development with C++" workload
	* You can use the full Visual Studio IDE or just the Build Tools
	* The C++ CMake tools component (included by default) provides CMake and Ninja
	* Download from [visualstudio.microsoft.com](https://visualstudio.microsoft.com)

2. **Git** for cloning the repository
	* Download from [git-scm.com](https://git-scm.com)
	* Make sure to include Git in your PATH during installation

### Verifying Your Installation

Open a **Developer Command Prompt for VS 2022** (or x64 Native Tools Command Prompt) and verify the tools are available:

```cmd
cl
cmake --version
ninja --version
git --version
```

Each command should produce output showing the tool is installed. The `cl` command is the Microsoft C++ compiler.

## Cloning the Repository

Clone NVGT with its submodules:

```cmd
git clone --recursive https://github.com/samtupy/nvgt.git
cd nvgt
```

If you've already cloned without `--recursive`, initialize the submodules:

```cmd
git submodule update --init --recursive
```

The `extra` directory contains additional plugins and resources that are fetched as submodules.

## Prebuilt Dependencies

NVGT's dependencies come prebuilt to save build time. The CMake configuration automatically downloads them.

The Windows dependencies archive (`windev.zip`) is downloaded from `https://nvgt.dev/windev.zip` and extracted to the `windev` folder in the repository root. This happens automatically during the configure step.

If you prefer to build dependencies yourself, see the "Building Dependencies Manually" section below.

## Building NVGT

### Using CMake Presets

NVGT uses CMake presets for easy configuration. From a **Developer Command Prompt for VS 2022**, navigate to the NVGT repository and run:

```cmd
cmake --preset windows
cmake --build --preset windows
```

That's it! The first command configures the build, downloading dependencies if needed. The second command compiles everything.

### Build Output

After a successful build, you'll find the following in the `release` directory:

* `nvgt.exe` - The main NVGT interpreter and compiler (console subsystem)
* `nvgtw.exe` - The windowed NVGT executable (no console window)
* `lib/` - Shared library plugins (.dll files) and runtime libraries
* `stub/` - Stub executables that compiled games are built into
	* `nvgt_windows.bin` - Windows stub with GUI subsystem
	* `nvgt_windows_nc.bin` - Windows stub with console subsystem

### Debug Builds

For development and debugging, use the debug preset:

```cmd
cmake --preset windows-debug
cmake --build --preset windows-debug
```

Debug builds include debugging symbols and disable optimizations, making it easier to track down issues.

## Build Options

You can customize the build by passing options during configuration. Options are remembered for subsequent builds in that build directory.

### Common Options

| Option | Default | Description |
|--------|---------|-------------|
| `NVGT_STUBS` | ON | Build the game stubs |
| `NVGT_PLUGINS` | ON | Build plugins |
| `NVGT_SHARED_PLUGINS` | ON | Build plugins as DLLs |
| `NVGT_UPX` | OFF | Create UPX-packed stubs (requires UPX in PATH) |
| `NVGT_COPY_LIBS` | ON | Copy runtime DLLs to release/lib |

### Examples

Skip building stubs (faster iteration during development):

```cmd
cmake --preset windows -DNVGT_STUBS=OFF
cmake --build --preset windows
```

Disable specific plugins:

```cmd
cmake --preset windows -DNVGT_PLUGIN_CURL=OFF -DNVGT_PLUGIN_GIT=OFF
cmake --build --preset windows
```

Build with UPX compression (requires [UPX](https://upx.github.io/) installed):

```cmd
cmake --preset windows -DNVGT_UPX=ON
cmake --build --preset windows
```

Link specific plugins statically:

```cmd
cmake --preset windows "-DNVGT_STATIC_PLUGINS=sqlite;unicode"
cmake --build --preset windows
```

### Viewing All Options

To see all available options and their current values:

```cmd
cmake -LH build/windows
```

## Running the Test Suite

After building, you can run NVGT's automated tests to verify everything works correctly:

```cmd
release\nvgt.exe test\tests.nvgt -- -n
```

The `-n` flag runs tests without user interaction (non-interactive mode). You should see output indicating which tests pass.

For more verbose output or to run specific test levels:

```cmd
release\nvgt.exe test\tests.nvgt -- -n -l3
```

The `-l3` flag runs level 3 tests, which include slower comprehensive tests.

## Installing NVGT

To install NVGT to a system location (default `C:\nvgt`):

```cmd
cmake --install build/windows
```

To install to a custom location:

```cmd
cmake --install build/windows --prefix "D:\MyNVGT"
```

## Building Dependencies Manually

If you want to build dependencies yourself instead of using the prebuilt archive:

1. Clone with submodules (the vcpkg submodule is required):
	```cmd
	git clone --recursive https://github.com/samtupy/nvgt.git
	```

2. Configure with the build option:
	```cmd
	cmake --preset windows -DNVGT_DEPS=build
	```

This runs `vcpkg/build_dependencies.py`, which uses vcpkg to build all dependencies. This process can take a significant amount of time (30+ minutes depending on your system).

See the `vcpkg/readme.md` file for more details on the dependency build process.

### Using External Dependencies

If you have dependencies built elsewhere:

```cmd
cmake --preset windows -DNVGT_DEPS_PATH=D:\path\to\deps
```

Or to skip dependency management entirely (use whatever is in place):

```cmd
cmake --preset windows -DNVGT_DEPS=unmanaged
```

## Troubleshooting

### "cl is not recognized"

You're not in a Developer Command Prompt. Either:
* Open "Developer Command Prompt for VS 2022" from the Start menu
* Or run `vcvarsall.bat x64` from your Visual Studio installation

### CMake can't find Ninja

Install the C++ CMake tools component in Visual Studio, or install Ninja separately and ensure it's in your PATH.

### Download fails for windev.zip

If the automatic download fails, you can manually download `https://nvgt.dev/windev.zip` and extract it to the `windev` folder in the repository root.

### Link errors about missing symbols

Ensure you cloned with `--recursive` to get all submodules. If not:
```cmd
git submodule update --init --recursive
```

### Build fails after updating

After pulling updates, you may need to reconfigure:
```cmd
cmake --preset windows --fresh
cmake --build --preset windows
```

The `--fresh` flag removes the cached configuration and starts fresh.

## Development Workflow

For active NVGT development, a typical workflow is:

1. Make code changes in the `src/` directory
2. Build without stubs for faster iteration:
	```cmd
	cmake --build --preset windows
	```
3. Test your changes:
	```cmd
	release\nvgt.exe your_test_script.nvgt
	```
4. When ready to test compilation, enable stubs and rebuild:
	```cmd
	cmake --preset windows -DNVGT_STUBS=ON
	cmake --build --preset windows
	```

### Working with Plugins

Plugins are located in the `plugin/` directory. Each plugin has its own CMakeLists.txt. To add a new plugin:

1. Create a directory under `plugin/`
2. Add a `CMakeLists.txt` using the `nvgt_plugin()` function
3. The plugin will automatically be discovered and built

Disable individual plugins during development:
```cmd
cmake --preset windows -DNVGT_PLUGIN_YOURPLUGIN=OFF
```

## Build Directory Structure

After configuration, the build directory (`build/windows/`) contains:

* `compile_commands.json` - For IDE/editor integration
* CMake cache and build files
* Object files and intermediate build artifacts
* `pdb/` - Debug symbol files (for debug builds)

The `release/` directory is where final outputs are copied, keeping it clean and consistent regardless of which build directory was used.

## Next Steps

After successfully building NVGT:

* Run the test suite to verify your build
* Try compiling and running example scripts from `test/case/`
* Read the documentation in `doc/` to understand NVGT's architecture
* Check the GitHub issues for areas where you can contribute

For questions or issues, visit the [NVGT GitHub repository](https://github.com/samtupy/nvgt) or the NVGT community forums.
