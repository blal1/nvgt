# set_basename
Set the filename of the path without changing its extension.

`spec::path& path::set_basename(const string&in basename);`

## Arguments:
* const string&in basename: the new name, without an extension.

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("saves/slot1.sav");
	p.set_basename("slot2");
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays saves/slot2.sav.
}
```
