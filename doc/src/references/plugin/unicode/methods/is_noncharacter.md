# is_noncharacter
Checks if the first codepoint in a string is a Unicode noncharacter.

`bool string.is_noncharacter();`

## Return Value:
True if the first codepoint is a noncharacter, false otherwise.

## Remarks:
Noncharacters are codepoints permanently reserved for internal use and should never appear in interchange. They include U+FFFE, U+FFFF, and the last two codepoints of each plane (U+1FFFE, U+1FFFF, etc.). Applications may use them internally but should not emit them in public data.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A noncharacter?", "A".is_noncharacter() ? "Yes" : "No"); // No
	alert("FFFE noncharacter?", "￾".is_noncharacter() ? "Yes" : "No"); // Yes
	alert("FFFF noncharacter?", "￿".is_noncharacter() ? "Yes" : "No"); // Yes
}
```
