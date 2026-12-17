# is_valid_char
Checks if the first codepoint in a string is a valid Unicode codepoint.

`bool string.is_valid_char();`

## Return Value:
True if the first codepoint is valid, false otherwise.

## Remarks:
A valid Unicode codepoint is one that falls within the defined Unicode range (U+0000 to U+10FFFF) and is not a surrogate codepoint or noncharacter. This is a broad validity check for codepoint values.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A valid char?", "A".is_valid_char() ? "Yes" : "No"); // Yes
	alert("Space valid char?", " ".is_valid_char() ? "Yes" : "No"); // Yes
	alert("Emoji valid?", "\U0001F600".is_valid_char() ? "Yes" : "No"); // Yes (grinning face)
}
```
