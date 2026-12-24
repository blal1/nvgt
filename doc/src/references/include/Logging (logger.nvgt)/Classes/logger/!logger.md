# logger
This class provides simple logging functionality for writing timestamped entries to log files.

`logger();`

## Remarks:
When constructed, the logger is initialized with the following default values:
* `date_format`: "<dd>/<mm>/<y>, <hh>:<nn>:<ss> <TT>"
* `date_all_entries`: false
* `overwrite_file`: false
* `always_include_header`: false
* `header_text`: "" (empty)
* `footer_text`: "" (empty)

You should configure the properties as needed before adding entries and writing to a file.

## Example:

```NVGT
#pragma console
#include "logger.nvgt"

void main() {
	logger log;
	log.add_entry("Test entry 1");
	log.add_entry("Test entry 2");
	log.write("test.log", true);
	println("Log written!");
}
```
