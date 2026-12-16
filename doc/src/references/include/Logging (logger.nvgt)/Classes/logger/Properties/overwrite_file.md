# overwrite_file
Controls whether the log file is overwritten or appended to.

`bool logger::overwrite_file;`

## Remarks:
When set to true, the log file is completely overwritten each time `write` is called. When false (the default), new entries are appended to the existing file.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.overwrite_file = true; // Start fresh each time
	log.add_entry("New session");
	log.write("fresh.log", true);
}
```
