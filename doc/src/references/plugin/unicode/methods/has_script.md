# has_script
Checks if the first codepoint in a string belongs to a specified script.

`bool string.has_script(const string& script);`

## Arguments:
* const string& script: a four-letter ISO 15924 script code to check against.

## Return Value:
True if the character belongs to the specified script, false otherwise.

## Remarks:
This method checks if a character belongs to the given script. Some characters may belong to multiple scripts (script extensions), so this method may return true even if `get_script()` returns a different primary script.

Common script codes to check:
* "Latn" - Latin
* "Cyrl" - Cyrillic
* "Grek" - Greek
* "Arab" - Arabic
* "Hebr" - Hebrew
* "Hani" - Han (CJK ideographs)

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Check Latin characters
	alert("A is Latin?", "A".has_script("Latn") ? "Yes" : "No"); // Yes
	alert("A is Cyrillic?", "A".has_script("Cyrl") ? "Yes" : "No"); // No
	
	// Check Greek
	alert("Alpha is Greek?", "α".has_script("Grek") ? "Yes" : "No"); // Yes
	alert("Alpha is Latin?", "α".has_script("Latn") ? "Yes" : "No"); // No
	
	// Useful for detecting mixed-script text (potential spoofing)
	string text = "pаypal"; // Contains Cyrillic 'а' that looks like Latin 'a'
	bool has_cyrillic = false;
	for (uint i = 0; i < text.length(); i++) {
		string ch = text.substr(i, 1);
		if (ch.has_script("Cyrl")) {
			has_cyrillic = true;
			break;
		}
	}
	if (has_cyrillic)
		alert("Warning", "Text contains Cyrillic characters!");
}
```
