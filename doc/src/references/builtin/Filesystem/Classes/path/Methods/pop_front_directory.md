# pop_front_directory
Remove the first directory of the path.

`spec::path& path::pop_front_directory();`

## Returns:
spec::path&: this path, so calls can be chained.

## Remarks:
An exception is thrown if the path has no directories, so check that its depth is greater than 0 first.

## Example:
```NVGT
void main() {
	spec::path p("sounds/monsters/wolf.ogg");
	p.pop_front_directory();
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays monsters/wolf.ogg.
}
```
