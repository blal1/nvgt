# glob_options
Options that control the behavior of the `glob()` function.

## Values:
* GLOB_DEFAULT: Default globbing behavior.
* GLOB_IGNORE_HIDDEN: Treat files starting with a dot as hidden and exclude them from results.
* GLOB_FOLLOW_SYMLINKS: Follow symbolic links when traversing directories.
* GLOB_CASELESS: Perform case-insensitive pattern matching.

## Remarks:
These flags can be combined using the bitwise OR operator (`|`) to enable multiple options simultaneously.

## Example:
```nvgt
void main() {
	// Find all .txt files, ignoring hidden files
	string[]@ files = glob("**/*.txt", GLOB_IGNORE_HIDDEN);
	
	// Case-insensitive search for images
	string[]@ images = glob("*.PNG", GLOB_CASELESS);
	
	// Combine multiple options
	string[]@ all = glob("**/*", GLOB_IGNORE_HIDDEN | GLOB_FOLLOW_SYMLINKS);
}
```
