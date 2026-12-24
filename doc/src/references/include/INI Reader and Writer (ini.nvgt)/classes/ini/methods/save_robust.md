# save_robust
This function is similar to `ini::save()`, but it first copies the existing file to one of the same name with `_robust` added. If saving fails the copy is put back, and if it succeeds the copy is deleted. If your program crashes or the computer turns off while the file is written, the copy is still there.

`bool ini::save_robust(string filename, bool indent = false);`

## Arguments:
* string filename: the name of the file to write to.
* bool indent = false:  If this is set to true, all keys in every named section will be preceded by a tab character in the final output.

## Returns:
bool: true if the data was successfully saved, false otherwise. This also returns false if the object is empty, in which case the file isn't touched.
