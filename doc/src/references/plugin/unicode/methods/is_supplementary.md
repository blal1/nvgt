# is_supplementary
Checks if the first codepoint in a string is in a supplementary Unicode plane.

`bool string.is_supplementary();`

## Return Value:
True if the first codepoint is in a supplementary plane (U+10000 and above), false otherwise.

## Remarks:
Supplementary characters are those outside the Basic Multilingual Plane (BMP), requiring more than 16 bits to represent. This includes many emoji, historic scripts, mathematical symbols, and CJK extension characters. These characters require 4 bytes in UTF-8 or surrogate pairs in UTF-16.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A supplementary?", "A".is_supplementary() ? "Yes" : "No"); // No (BMP)
	alert("Emoji supplementary?", "\U0001F600".is_supplementary() ? "Yes" : "No"); // Yes
	alert("Musical note?", "\U0001D11E".is_supplementary() ? "Yes" : "No"); // Yes (G clef)
}
```
