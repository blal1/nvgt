# load
Loads a dynamic library from disk.

`bool load(const string& in filename);`

## Arguments:
* const string& in filename: the path to the library file (.dll on Windows, .so on Linux, .dylib on macOS).

## Returns:
bool: true if the library was loaded successfully, false otherwise.

## Remarks:
The library must be loaded before you can call any functions from it. If the library is already loaded, this method returns false without reloading.

The filename can be an absolute path, a relative path, or just the library name. When only a name is provided, the system searches standard library paths. On Windows, this includes the application directory, system directories, and directories in the PATH environment variable.

## Example:
```nvgt
void main() {
	library lib;
	if (!lib.load("user32.dll")) {
		alert("Error", "Failed to load library");
		return;
	}
	// Library is now ready to use
}
```
