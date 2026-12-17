# is_control
Checks if the first codepoint in a string is a control character.

`bool string.is_control();`

## Return Value:
True if the first codepoint is a control character, false otherwise.

## Remarks:
Control characters are non-printing characters used for text formatting and device control, including characters like tab, newline, carriage return, and the ASCII control codes (0x00-0x1F and 0x7F-0x9F).

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("Tab control?", "\t".is_control() ? "Yes" : "No"); // Yes
	alert("Newline control?", "\n".is_control() ? "Yes" : "No"); // Yes
	alert("Carriage return?", "\r".is_control() ? "Yes" : "No"); // Yes
	alert("Escape control?", "\x1b".is_control() ? "Yes" : "No"); // Yes
	alert("Space control?", " ".is_control() ? "Yes" : "No"); // No
	alert("A control?", "A".is_control() ? "Yes" : "No"); // No
}
```
