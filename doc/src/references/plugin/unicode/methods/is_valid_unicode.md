# is_valid_unicode
Checks if a string contains valid UTF-8 encoded text.

`bool string.is_valid_unicode();`

## Return Value:
True if the string is valid UTF-8, false otherwise.

## Remarks:
This method validates that every byte sequence in the string forms valid UTF-8. Invalid UTF-8 can occur when reading binary data, corrupted files, or text encoded in a different character set.

This check is useful before performing Unicode operations on strings from untrusted sources.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string valid = "Hello, World!";
	string also_valid = "éèê"; // Various accented e's
	
	alert("ASCII valid?", valid.is_valid_unicode() ? "Yes" : "No"); // Yes
	alert("Accented valid?", also_valid.is_valid_unicode() ? "Yes" : "No"); // Yes
	
	// Most strings in NVGT are valid UTF-8, but you might encounter
	// invalid data when reading from external sources
}
```
