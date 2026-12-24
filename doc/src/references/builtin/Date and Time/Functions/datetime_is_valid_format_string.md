# datetime_is_valid_format_string
Check if a string is exactly one of the standard date/time format strings.

`bool datetime_is_valid_format_string(const string&in fmt);`

## Arguments:
* const string&in fmt: the format string to check.

## Returns:
bool: true if the string is equal to one of the `DATE_TIME_FORMAT` constants, false otherwise.

## Remarks:
Despite its name, this function does not check whether a format string of your own is usable. It returns false for `%Y-%m-%d`, even though `datetime::format()` accepts that. Such a check isn't needed: every string can be used as a format, and characters that aren't part of a specifier are simply copied.

To check a string that contains a date, use `datetime_is_valid_format()`.

## Example:
```NVGT
void main() {
	alert("ISO 8601", datetime_is_valid_format_string(DATE_TIME_FORMAT_ISO8601) ? "standard" : "not standard"); // standard
	alert("%Y-%m-%d", datetime_is_valid_format_string("%Y-%m-%d") ? "standard" : "not standard"); // not standard
}
```
