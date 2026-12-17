# find
Searches for a substring within a string, with optional case sensitivity.

`uint64[]@ string.find(const string& needle, const bool case_sensitive);`

## Arguments:
* const string& needle: the substring to search for.
* const bool case_sensitive: if true, search is case-sensitive; if false, search ignores case differences.

## Return Value:
An array of two `uint64` values:
* Index 0: the starting byte position of the match (or the string length if not found).
* Index 1: the ending byte position of the match (exclusive).

If the substring is not found, both values equal the length of the string being searched.

## Remarks:
This method performs Unicode-aware substring searching. For case-insensitive search, it uses case folding to properly handle special characters like the German eszett.

The returned positions are byte offsets in the UTF-8 encoded string, not character or codepoint positions.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string text = "Hello World, hello universe!";
	
	// Case-sensitive search
	uint64[]@ result = text.find("hello", true);
	if (result[0] < text.length())
		alert("Found", "Found 'hello' at position " + result[0]); // Position 13
	else
		alert("Not found", "'hello' not found (case-sensitive)");
	
	// Case-insensitive search
	@result = text.find("hello", false);
	alert("Found", "Found 'hello' (case-insensitive) at position " + result[0]); // Position 0
	
	// Extract the matched substring
	string match = text.substr(result[0], result[1] - result[0]);
	alert("Match", "Matched: " + match); // "Hello"
	
	// Search for non-existent substring
	@result = text.find("xyz", true);
	if (result[0] >= text.length())
		alert("Not found", "'xyz' was not found");
}
```
