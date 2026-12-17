# is_alphabetic
Checks if the first codepoint in a string is an alphabetic character.

`bool string.is_alphabetic();`

## Return Value:
True if the first codepoint is alphabetic, false otherwise.

## Remarks:
This method checks the Unicode Alphabetic property, which includes letters from all scripts (Latin, Greek, Cyrillic, Arabic, etc.) as well as some other characters that are considered alphabetic for text processing purposes.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A alphabetic?", "A".is_alphabetic() ? "Yes" : "No"); // Yes
	alert("a alphabetic?", "a".is_alphabetic() ? "Yes" : "No"); // Yes
	alert("5 alphabetic?", "5".is_alphabetic() ? "Yes" : "No"); // No
	alert("! alphabetic?", "!".is_alphabetic() ? "Yes" : "No"); // No
	
	// Works with non-Latin scripts
	alert("Greek alpha?", "α".is_alphabetic() ? "Yes" : "No"); // Yes (alpha)
	alert("Cyrillic A?", "А".is_alphabetic() ? "Yes" : "No"); // Yes
	alert("Chinese char?", "中".is_alphabetic() ? "Yes" : "No"); // Yes (CJK)
}
```
