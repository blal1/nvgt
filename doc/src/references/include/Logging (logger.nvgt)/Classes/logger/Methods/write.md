# write
Writes accumulated log entries to a file.

`bool logger::write(string filename, bool reset_text);`

## Arguments:
* string filename: the path to the log file.
* bool reset_text: if true, clears the entry buffer after writing and appends the footer text.

## Returns:
bool: true if the log was written successfully, false if there were no entries to write or the file could not be opened.

## Remarks:
The behavior depends on several properties:
* If `overwrite_file` is true, the file is overwritten; otherwise, entries are appended.
* If the file is empty or `always_include_header` is true, the `header_text` is written first.
* If `reset_text` is true and `footer_text` is not empty, the footer is appended after the entries.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.header_text = "--- Session Start ---";
	log.footer_text = "--- Session End ---";
	
	log.add_entry("Event 1");
	log.add_entry("Event 2");
	
	// Write and reset
	if (log.write("session.log", true)) {
		println("Log written and cleared.");
	}
	
	// Add more entries for next write
	log.add_entry("New session event");
	log.write("session.log", true);
}
```
