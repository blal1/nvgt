# glob_options
Options that control the behavior of the `glob()` function.

## Values:
* GLOB_DEFAULT: Default globbing behavior.
* GLOB_IGNORE_HIDDEN: Treat files starting with a dot as hidden and exclude them from results.
* GLOB_FOLLOW_SYMLINKS: Follow symbolic links when traversing directories.
* GLOB_CASELESS: Perform case-insensitive pattern matching.

## Remarks:
These flags can be combined using the bitwise OR operator (`|`) to enable multiple options. The result of `|` is an integer, so it has to be converted back with `glob_options(...)`, as in the example.

## Example:
```NVGT
void main() {
	// Everything in the current directory, except what starts with a dot.
	string[]@ visible = glob("*", GLOB_IGNORE_HIDDEN);
	alert("Visible entries", visible.length());
	// Find sounds whether their extension is ogg, OGG or Ogg.
	string[]@ sounds = glob("sounds/*.ogg", GLOB_CASELESS);
	alert("Sounds", sounds.length());
	// Combine several options.
	string[]@ both = glob("sounds/*.ogg", glob_options(GLOB_IGNORE_HIDDEN | GLOB_CASELESS));
	alert("Sounds that are not hidden", both.length());
}
```
