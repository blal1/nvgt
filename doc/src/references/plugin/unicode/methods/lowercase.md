# lowercase
Converts a string to lowercase using Unicode case mapping rules.

`string string.lowercase();`

`string string.lowercase(const string& locale);`

## Arguments (locale overload):
* const string& locale: a locale identifier (e.g., "tr" for Turkish, "lt" for Lithuanian) for language-specific case mapping rules.

## Return Value:
A new string with all characters converted to lowercase.

## Remarks:
This method performs full Unicode case mapping, which correctly handles characters beyond ASCII such as accented letters, Greek, Cyrillic, and other scripts. The locale-aware overload applies language-specific rules; for example, Turkish has special handling for dotted and dotless i.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string text = "HELLO WORLD!";
	alert("Lowercase", text.lowercase()); // "hello world!"
	
	// Greek uppercase sigma
	string greek = "Σ"; // Capital sigma
	alert("Greek lowercase", greek.lowercase()); // Lowercase sigma
	
	// Turkish locale - special handling of I
	string turkish_i = "I";
	alert("Standard lowercase", turkish_i.lowercase()); // "i"
	alert("Turkish lowercase", turkish_i.lowercase("tr")); // Dotless i
}
```
