# date_all_entries
Controls whether each entry is automatically timestamped.

`bool logger::date_all_entries;`

## Remarks:
When set to true, each entry added via `add_entry` will be prefixed with a timestamp in the format specified by `date_format`. Defaults to false.

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.date_all_entries = true;
	log.add_entry("This entry has a timestamp");
	log.write("dated.log", true);
}
```
