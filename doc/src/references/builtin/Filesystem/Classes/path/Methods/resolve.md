# resolve
Resolve a path against this one, which replaces this path if it is absolute, or is appended to it if it is relative.

`spec::path& path::resolve(const spec::path&in path);`

## Arguments:
* const spec::path&in path: the path to resolve.

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("/games/castle/", spec::PATH_STYLE_UNIX);
	p.resolve(spec::path("sounds/door.ogg", spec::PATH_STYLE_UNIX));
	alert("Relative", p.to_string(spec::PATH_STYLE_UNIX)); // Displays /games/castle/sounds/door.ogg.
	p.resolve(spec::path("/music/title.ogg", spec::PATH_STYLE_UNIX));
	alert("Absolute", p.to_string(spec::PATH_STYLE_UNIX)); // Displays /music/title.ogg.
}
```
