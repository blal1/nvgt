# datetime_is_valid_format_string
Check if a string is a valid date/time format specifier.

`bool datetime_is_valid_format_string(const string&in fmt);`

## Arguments:
* const string&in fmt: the format string to check.

## Returns:
bool: true if the format string contains valid date/time format specifiers.

## Remarks:
This function checks if the input string contains valid format specifiers that can be used with `datetime::format()` or `parse_datetime()`.

Format specifiers include:
* `%Y` - four-digit year
* `%m` - two-digit month
* `%d` - two-digit day
* `%H` - two-digit hour (24-hour)
* `%M` - two-digit minute
* `%S` - two-digit second
* And many others

## Example:
```NVGT
void main() {
	// Valid format strings
	alert("%Y-%m-%d", datetime_is_valid_format_string("%Y-%m-%d") ? "valid" : "invalid");
	alert("%H:%M:%S", datetime_is_valid_format_string("%H:%M:%S") ? "valid" : "invalid");
	
	// String without format specifiers
	alert("Plain text", datetime_is_valid_format_string("hello") ? "valid" : "invalid");
}
```
