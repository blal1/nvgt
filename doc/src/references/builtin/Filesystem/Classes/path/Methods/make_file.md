# make_file
Turn the path into a file, moving its last directory, if any, into its filename.

`spec::path& path::make_file();`

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("sounds/monsters/");
	p.make_file();
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays sounds/monsters without a slash at the end.
}
```
