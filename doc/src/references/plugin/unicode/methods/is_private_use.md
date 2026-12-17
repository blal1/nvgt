# is_private_use
Checks if the first codepoint in a string is in a Private Use Area.

`bool string.is_private_use();`

## Return Value:
True if the first codepoint is in a Private Use Area, false otherwise.

## Remarks:
Private Use Areas are ranges of codepoints (U+E000 to U+F8FF, and supplementary areas) reserved for private agreement between parties. They have no standard meaning and are used by applications, fonts, or organizations for custom characters. For example, some fonts use private use codepoints for custom icons.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A private use?", "A".is_private_use() ? "Yes" : "No"); // No
	alert("E000 private use?", "".is_private_use() ? "Yes" : "No"); // Yes
	alert("F8FF private use?", "".is_private_use() ? "Yes" : "No"); // Yes (Apple logo in some fonts)
}
```
