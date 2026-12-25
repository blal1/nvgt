# make_directory
Turn the path into a directory, moving its filename, if any, onto the end of its directories.

`spec::path& path::make_directory();`

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("sounds/monsters");
	alert("Filename", p.filename); // Displays monsters, since nothing says that this is a directory.
	p.make_directory();
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays sounds/monsters/ with a slash at the end.
}
```
