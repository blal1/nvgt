# is_nfc
Checks if a string is already in Unicode Normalization Form C (NFC).

`bool string.is_nfc();`

## Return Value:
True if the string is in NFC form, false otherwise.

## Remarks:
This method checks whether a string is already normalized to NFC without actually performing the normalization. This is useful when you want to conditionally normalize strings only when needed, avoiding unnecessary processing for already-normalized text.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string composed = "é"; // Precomposed e-acute (already NFC)
	string decomposed = "é"; // e + combining acute (not NFC)
	
	alert("Composed is NFC?", composed.is_nfc() ? "Yes" : "No"); // Yes
	alert("Decomposed is NFC?", decomposed.is_nfc() ? "Yes" : "No"); // No
	
	// Conditionally normalize
	string input = decomposed;
	if (!input.is_nfc())
		input = input.to_nfc();
	alert("Normalized", input);
}
```
