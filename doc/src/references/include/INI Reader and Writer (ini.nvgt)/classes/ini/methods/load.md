# load
Load an INI file.

`bool ini::load(string filename, bool robust = true);`

## Arguments:
* string filename: the name of the ini file to load.
* bool robust = true: if true and the file contains something that can't be parsed, the file is copied to a file of the same name with `_load_robust` added. This way the data isn't lost if your program then creates a new configuration in its place.

## Returns:
bool: true if the ini data was successfully loaded, false otherwise.

## Remarks:
Any data the object held before is replaced. If the file contains an error, the object is empty afterwards. If the file doesn't exist, can't be opened or is empty, this fails too, but the object keeps its data. If it fails, `get_error_text()` returns the reason, and `get_error_line()` the line that could not be parsed.
