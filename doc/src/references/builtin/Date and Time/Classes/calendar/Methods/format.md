# format
Create a string from the date and time, following a template.

`string calendar::format(const string&in fmt);`

## Arguments:
* const string&in fmt: the template. The specifiers in it are replaced by parts of the date and everything else is copied as it is.

## Returns:
string: the formatted date and time.

## Remarks:
The specifiers are the same as for `datetime::format()`, which lists all of them. The constants described under Date Time Formats can be used as well.

The timezone specifiers `%z` and `%Z` produce the calendar's own offset from UTC, for example `+01:00` and `+0100`.

## Example:
```NVGT
void main() {
	calendar c;
	alert("Short", c.format("%Y-%m-%d %H:%M"));
	alert("Long", c.format("%W, %B %e, %Y at %h:%M %A"));
	alert("ISO 8601", c.format(DATE_TIME_FORMAT_ISO8601));
}
```
