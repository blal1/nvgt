# reset
Clears all accumulated log entries from the buffer.

`void logger::reset();`

## Remarks:
This method clears the internal entry buffer without writing to a file. Use this if you want to discard accumulated entries or start fresh after writing.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.add_entry("Entry 1");
	log.add_entry("Entry 2");
	log.reset(); // Clear entries without writing
	log.add_entry("Fresh start");
	log.write("clean.log", true);
}
```
