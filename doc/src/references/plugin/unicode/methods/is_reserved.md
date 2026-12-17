# is_reserved
Checks if the first codepoint in a string is reserved for future Unicode use.

`bool string.is_reserved();`

## Return Value:
True if the first codepoint is reserved, false otherwise.

## Remarks:
Reserved codepoints are unassigned positions in the Unicode codespace that are set aside for future character assignments. Text should generally not contain reserved codepoints, as they have no defined meaning.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A reserved?", "A".is_reserved() ? "Yes" : "No"); // No
	alert("5 reserved?", "5".is_reserved() ? "Yes" : "No"); // No
	
	// Most commonly used characters are not reserved
}
```
