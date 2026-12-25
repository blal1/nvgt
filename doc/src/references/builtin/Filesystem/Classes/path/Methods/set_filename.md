# set_filename
Set the filename of the path, including its extension.

`spec::path& path::set_filename(const string&in filename);`

## Arguments:
* const string&in filename: the filename to set. An empty filename makes the path a directory.

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("saves/slot1.sav");
	p.set_filename("options.ini");
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays saves/options.ini.
}
```
