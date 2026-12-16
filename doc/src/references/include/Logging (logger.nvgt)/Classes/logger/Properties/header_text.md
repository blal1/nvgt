# header_text
Text to write at the beginning of a log file.

`string logger::header_text;`

## Remarks:
If set, this text is written at the start of the log file when writing to a new file or when `always_include_header` is true. Defaults to an empty string.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.header_text = "=== Application Log ===\nVersion 1.0\n";
	log.add_entry("Started");
	log.write("app.log", true);
}
```
