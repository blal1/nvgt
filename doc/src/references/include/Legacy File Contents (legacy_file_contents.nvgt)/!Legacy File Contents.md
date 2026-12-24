# Legacy File Contents (legacy_file_contents.nvgt)

This include provides functions to read or write a whole file in a single call. NVGT now has such functions built in, so it only exists for older code that uses it.

## Migration Guide

In new code, use the built-in functions instead:

* Replace `get_file_contents(filename)` with `file_get_contents(filename)`.
* Replace `put_file_contents(filename, content)` with `file_put_contents(filename, content)`.
* Replace `put_file_contents(filename, content, true)` with `file_put_contents(filename, content, true)`.

## Functions

### get_file_contents

Reads the entire contents of a file into a string.

`string get_file_contents(const string&in filename);`

#### Arguments
* const string&in filename: the path of the file to read.

#### Returns
string: the contents of the file, or an empty string if the file doesn't exist or is empty.

### put_file_contents

Writes a string to a file.

`bool put_file_contents(const string&in filename, const string&in content, bool a = false);`

#### Arguments
* const string&in filename: the path of the file to write.
* const string&in content: the text or data to write.
* bool a = false: true to add the content to the end of the file, false to replace what the file contains.

#### Returns
bool: true if everything was written, false otherwise.

## Example

```NVGT
#pragma console
#include "legacy_file_contents.nvgt"

void main() {
	if (!put_file_contents("test.txt", "Hello, NVGT!")) {
		println("The file could not be written.");
		return;
	}
	put_file_contents("test.txt", " This was added later.", true);
	println(get_file_contents("test.txt"));
	file_delete("test.txt");
}
```

## Remarks

The files are opened in binary mode, so the contents are read and written exactly as they are, without any conversion of line endings.
