# add_entry
Adds a new entry to the log buffer.

`void logger::add_entry(string the_entry);`

## Arguments:
* string the_entry: the text to add as a log entry.

## Remarks:
If `date_all_entries` is set to true, each entry will be automatically prefixed with a timestamp in the format specified by `date_format`.

Entries are accumulated in memory until you call the `write` method to save them to a file.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.date_all_entries = true;
	log.add_entry("Application started");
	log.add_entry("User logged in");
	log.add_entry("Processing complete");
	log.write("activity.log", true);
}
```
