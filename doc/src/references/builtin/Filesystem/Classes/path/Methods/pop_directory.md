# pop_directory
Remove the last directory of the path.

`spec::path& path::pop_directory();`

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("sounds/monsters/wolf.ogg");
	p.pop_directory();
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays sounds/wolf.ogg.
}
```
