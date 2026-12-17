# uppercase
Converts a string to uppercase using Unicode case mapping rules.

`string string.uppercase();`

`string string.uppercase(const string& locale);`

## Arguments (locale overload):
* const string& locale: a locale identifier (e.g., "tr" for Turkish, "lt" for Lithuanian) for language-specific case mapping rules.

## Return Value:
A new string with all characters converted to uppercase.

## Remarks:
This method performs full Unicode case mapping, correctly handling characters beyond ASCII. The locale-aware overload applies language-specific rules; for example, the German sharp s (eszett) may expand to "SS", and Turkish has special handling for dotted and dotless i.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string text = "hello world!";
	alert("Uppercase", text.uppercase()); // "HELLO WORLD!"
	
	// German sharp s expansion
	string german = "straße"; // strasse with eszett
	alert("German uppercase", german.uppercase()); // "STRASSE"
	
	// Turkish locale - special handling of i
	string turkish_i = "i";
	alert("Standard uppercase", turkish_i.uppercase()); // "I"
	alert("Turkish uppercase", turkish_i.uppercase("tr")); // Dotted I
}
```
