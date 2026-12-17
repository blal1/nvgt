# is_alphanumeric
Checks if the first codepoint in a string is alphanumeric (alphabetic or numeric).

`bool string.is_alphanumeric();`

## Return Value:
True if the first codepoint is alphabetic or numeric, false otherwise.

## Remarks:
This method returns true if the character would return true for either `is_alphabetic()` or `is_numeric()`. It's useful for validating identifiers, usernames, or other text that should contain only letters and numbers.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A alphanumeric?", "A".is_alphanumeric() ? "Yes" : "No"); // Yes
	alert("5 alphanumeric?", "5".is_alphanumeric() ? "Yes" : "No"); // Yes
	alert("_ alphanumeric?", "_".is_alphanumeric() ? "Yes" : "No"); // No
	alert("! alphanumeric?", "!".is_alphanumeric() ? "Yes" : "No"); // No
	alert("space alphanumeric?", " ".is_alphanumeric() ? "Yes" : "No"); // No
	
	// Validate a simple identifier
	string id = "user123";
	bool valid = true;
	for (uint i = 0; i < id.length() && valid; i++) {
		valid = id.substr(i, 1).is_alphanumeric();
	}
	alert("ID valid?", valid ? "Yes" : "No");
}
```
