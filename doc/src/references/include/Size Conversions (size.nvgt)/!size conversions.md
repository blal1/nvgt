# Size Conversions Include
This include provides a function that turns a number of bytes into text that people can read easily, such as "1.5KB", and constants for the usual units. They are useful for things like showing the progress of a download.

Each unit is 1024 times as large as the previous one.

`#include "size.nvgt"`

The include works on all platforms and needs no plugin. The function can be called from any thread.

## Example
```NVGT
#include "size.nvgt"

void main() {
	uint64 limit = 5 * MEGABYTES;
	alert("Limit", "Files can have up to " + size_to_string(limit) + ", which is " + limit + " bytes.");
}
```
