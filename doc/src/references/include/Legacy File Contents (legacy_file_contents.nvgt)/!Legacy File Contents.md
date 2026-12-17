# Legacy File Contents (legacy_file_contents.nvgt)

This include provides simple functions to read or write an entire file's contents in a single call.

**Note:** These functions now exist in NVGT's core as `file_get_contents()` and `file_put_contents()`. This include exists for backwards compatibility with older code and as example implementations.

## Migration Guide

If you're using this include, consider migrating to the built-in functions:

| Legacy Function | Built-in Equivalent |
|-----------------|---------------------|
| `get_file_contents(filename)` | `file_get_contents(filename)` |
| `put_file_contents(filename, content)` | `file_put_contents(filename, content)` |
| `put_file_contents(filename, content, true)` | `file_put_contents(filename, content, "a")` |

## Functions

### get_file_contents

Reads the entire contents of a file into a string.

```nvgt
string get_file_contents(const string&in filename);
```

#### Arguments
- const string&in filename: The path to the file to read

#### Returns
string: The file's contents, or an empty string if the file doesn't exist or is empty.

### put_file_contents

Writes a string to a file, optionally appending.

```nvgt
bool put_file_contents(const string&in filename, const string&in content, bool a = false);
```

#### Arguments
- const string&in filename: The path to the file to write
- const string&in content: The content to write
- bool a: If true, append to existing file; if false (default), overwrite

#### Returns
bool: True if the write succeeded, false otherwise.

## Example

```nvgt
#include "legacy_file_contents.nvgt"

void main() {
    // Write some data to a file
    string data = "Hello, NVGT!\nThis is a test file.";
    if (put_file_contents("test.txt", data)) {
        println("File written successfully");
    }
    
    // Read it back
    string contents = get_file_contents("test.txt");
    println("File contents: " + contents);
    
    // Append more data
    put_file_contents("test.txt", "\nAppended line.", true);
    
    // Read again to see the appended content
    contents = get_file_contents("test.txt");
    println("After append: " + contents);
}
```

## Remarks

The `get_file_contents()` function opens the file in binary read mode ("rb") to preserve exact byte content. It returns an empty string both when the file doesn't exist and when the file exists but is empty.

The `put_file_contents()` function uses binary write mode ("wb") for overwrite or binary append mode ("ab") when appending. This preserves exact byte content without any line ending conversions.

For new code, prefer using the built-in `file_get_contents()` and `file_put_contents()` functions which are more efficient and have additional features.
