# push_directory
Add a directory to the end of the path's directories.

`spec::path& path::push_directory(const string&in directory_name);`

## Arguments:
* const string&in directory_name: the directory to add. `.` is ignored and `..` removes the last directory if there is one.

## Returns:
spec::path&: this path, so calls can be chained.

## Example:
```NVGT
void main() {
	spec::path p("sounds/");
	p.push_directory("monsters").set_filename("wolf.ogg");
	alert("Path", p.to_string(spec::PATH_STYLE_UNIX)); // Displays sounds/monsters/wolf.ogg.
}
```
