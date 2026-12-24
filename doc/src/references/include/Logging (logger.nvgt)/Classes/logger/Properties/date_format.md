# date_format
The format string used for timestamps in log entries.

`string logger::date_format;`

## Remarks:
Default value: `"<dd>/<mm>/<y>, <hh>:<nn>:<ss> <TT>"`

Supported placeholders:
* `<d>`, `<D>`: day of month (no leading zero)
* `<dd>`, `<DD>`: day of month (with leading zero)
* `<w>`: weekday number
* `<W>`: weekday name
* `<m>`: month number (no leading zero)
* `<M>`: month name
* `<mm>`: month number (with leading zero)
* `<y>`: 4-digit year
* `<Y>`: 2-digit year
* `<h>`: 12-hour time (no leading zero)
* `<hh>`: 12-hour time (with leading zero)
* `<H>`: 24-hour time (no leading zero)
* `<HH>`: 24-hour time (with leading zero)
* `<n>`, `<N>`: minutes (no leading zero)
* `<nn>`, `<NN>`: minutes (with leading zero)
* `<s>`, `<S>`: seconds (no leading zero)
* `<ss>`, `<SS>`: seconds (with leading zero)
* `<tt>`: am/pm (lowercase)
* `<TT>`: AM/PM (uppercase)

## Example:

```NVGT
#include "logger.nvgt"

void main() {
	logger log;
	log.date_format = "<y>-<mm>-<dd> <HH>:<nn>:<ss>";
	log.date_all_entries = true;
	log.add_entry("ISO format timestamp");
	log.write("iso_log.txt", true);
}
```
