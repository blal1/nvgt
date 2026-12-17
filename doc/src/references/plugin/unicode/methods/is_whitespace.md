# is_whitespace
Checks if the first codepoint in a string is a whitespace character.

`bool string.is_whitespace();`

## Return Value:
True if the first codepoint is whitespace, false otherwise.

## Remarks:
This method checks the Unicode White_Space property, which includes space, tab, newline, and various other spacing characters like non-breaking space, em space, and line/paragraph separators.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("Space whitespace?", " ".is_whitespace() ? "Yes" : "No"); // Yes
	alert("Tab whitespace?", "\t".is_whitespace() ? "Yes" : "No"); // Yes
	alert("Newline whitespace?", "\n".is_whitespace() ? "Yes" : "No"); // Yes
	alert("A whitespace?", "A".is_whitespace() ? "Yes" : "No"); // No
	
	// Various Unicode whitespace characters
	alert("Non-breaking space?", " ".is_whitespace() ? "Yes" : "No"); // Yes
	alert("Em space?", " ".is_whitespace() ? "Yes" : "No"); // Yes
}
```
