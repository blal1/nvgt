# is_surrogate
Checks if the first codepoint in a string is a surrogate codepoint.

`bool string.is_surrogate();`

## Return Value:
True if the first codepoint is a surrogate (U+D800 to U+DFFF), false otherwise.

## Remarks:
Surrogate codepoints are reserved for UTF-16 encoding and should never appear as individual codepoints in well-formed UTF-8 text. If this method returns true for text that should be valid UTF-8, the text may be corrupted or improperly encoded.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A surrogate?", "A".is_surrogate() ? "Yes" : "No"); // No
	alert("Emoji surrogate?", "\U0001F600".is_surrogate() ? "Yes" : "No"); // No
	
	// In valid UTF-8, you should not encounter true surrogates
}
```
