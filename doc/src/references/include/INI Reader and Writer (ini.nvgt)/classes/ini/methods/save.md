# save
Save everything currently loaded to a file.

`bool ini::save(string filename, bool indent = false);`

## Arguments:
* string filename: the name of the file to write to.
* bool indent = false:  If this is set to true, all keys in every named section will be preceded by a tab character in the final output.

## Returns:
bool: true if the data was successfully saved, false otherwise. This also returns false if the object is empty, in which case the file isn't touched.
