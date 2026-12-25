# pop_front_directory
Remove the first directory of the path.

`spec::path& path::pop_front_directory();`

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("sounds/monsters/wolf.ogg");
	p.pop_front_directory();
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays monsters/wolf.ogg.
}
```
