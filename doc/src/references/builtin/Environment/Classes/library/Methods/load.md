# load
Loads a dynamic library from disk.

`bool library::load(const string&in filename);`

## Arguments:
* const string&in filename: the path to the library file (.dll on Windows, .so on Linux, .dylib on macOS).

## Returns:
bool: true if the library was loaded successfully, false otherwise.

## Remarks:
The library must be loaded before you can call any functions from it. If this object already has a library, this method returns false and the previous library stays loaded. Call unload first, or use one object for each library.

The filename can be an absolute path, a relative path, or just the name of the library. In this last case, the system looks for it in its usual places. On Windows, these include the directory of the game, the system directories and the directories of the PATH environment variable. For a library that comes with your game, give the full path, so that another file with the same name can't be loaded instead.

The library must be made for the same processor architecture as NVGT: a 32 bit DLL can't be loaded into a 64 bit game.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	library lib;
	if (lib.load("a_library_that_does_not_exist.dll")) alert("Info", "The library is ready to use.");
	else alert("Error", "The library could not be loaded.");
}
```
