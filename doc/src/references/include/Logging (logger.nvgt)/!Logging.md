# Logging
This include provides a simple logging class for writing timestamped entries to log files. Originally from BGT (Blastbay Game Toolkit), this class is useful for debugging, error tracking, and maintaining application logs.

`#include "logger.nvgt"`

## Example

```NVGT
#pragma console
#include "logger.nvgt"

void main() {
	logger log;
	log.header_text = "=== Application Log ===";
	log.footer_text = "=== End of Session ===";
	log.date_all_entries = true;
	
	log.add_entry("Application started");
	log.add_entry("Loading configuration...");
	log.add_entry("Configuration loaded successfully");
	
	if (log.write("app_log.txt", true)) {
		println("Log written successfully!");
	} else {
		println("Failed to write log.");
	}
}
```

## Remarks
The logger class supports customizable date formats, automatic timestamping of entries, file headers and footers, and both append and overwrite modes for writing logs.

Each log entry is stored in memory until you call the `write` method to save them to a file. You can reset the accumulated entries using the `reset` method.
