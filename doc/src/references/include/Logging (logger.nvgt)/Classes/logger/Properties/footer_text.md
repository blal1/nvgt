# footer_text
Text to write at the end of the log file when resetting.

`string logger::footer_text;`

## Remarks:
If set and `reset_text` is true when calling `write`, this text is appended after all entries. Useful for marking session boundaries. Defaults to an empty string.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.header_text = "--- Session Start ---";
	log.footer_text = "--- Session End ---";
	log.add_entry("Activity logged");
	log.write("session.log", true);
}
```
