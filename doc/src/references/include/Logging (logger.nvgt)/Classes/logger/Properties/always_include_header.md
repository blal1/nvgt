# always_include_header
Controls whether the header is written on every write operation.

`bool logger::always_include_header;`

## Remarks:
When set to true, the `header_text` is written before entries on every call to `write`, not just when the file is empty. Defaults to false.

This can be useful when you want to mark each writing session with a header.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.header_text = "\n=== New Write ===";
	log.always_include_header = true;
	log.add_entry("Entry in first write");
	log.write("multi.log", true);
	log.add_entry("Entry in second write");
	log.write("multi.log", true);
}
```
