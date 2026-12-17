# opEquals
Test if a string fully matches the regular expression pattern.

`bool regexp::opEquals(const string&in text) const;`

## Arguments:
* const string&in text: the text to test against the pattern.

## Returns:
bool: true if the entire text matches the pattern, false otherwise.

## Remarks:
This operator checks if the entire string matches the pattern, not just a substring. For partial matching, use the match() method with appropriate options.

## Example:
```nvgt
void main() {
	regexp email_pattern("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$");
	string valid = "user@example.com";
	string invalid = "not an email";
	alert("Valid email?", email_pattern == valid ? "Yes" : "No"); // Yes
	alert("Valid email?", email_pattern == invalid ? "Yes" : "No"); // No
}
```
