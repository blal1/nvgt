# datetime_is_valid_format
Check if a string contains a date/time in a recognized format.

`bool datetime_is_valid_format(const string&in datetime);`

## Arguments:
* const string&in datetime: the string to check.

## Returns:
bool: true if the string appears to contain a valid date/time in one of the standard formats.

## Remarks:
This function checks if the input string matches one of the standard date/time formats (ISO8601, RFC822, RFC1123, RFC850, RFC1036, HTTP, ASCTIME, or SORTABLE).

This is useful for validating user input or data from external sources before attempting to parse it.

Note that this function only checks if the string matches a format pattern; it does not validate that the date itself is valid (e.g., February 30th would still match).

## Example:
```NVGT
void main() {
	// Valid formats
	alert("ISO8601", datetime_is_valid_format("2026-10-05T14:30:15Z") ? "valid" : "invalid");
	alert("HTTP", datetime_is_valid_format("Mon, 05 Oct 2026 14:30:15 GMT") ? "valid" : "invalid");
	
	// Invalid format
	alert("Random text", datetime_is_valid_format("not a date") ? "valid" : "invalid");
}
```
