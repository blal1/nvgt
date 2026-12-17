# to_unaccented
Removes accents and diacritical marks from a string.

`string string.to_unaccented();`

## Return Value:
A new string with accents and diacritical marks removed.

## Remarks:
This method strips combining marks from characters, effectively converting accented letters to their base forms. For example, e-acute becomes "e", n-tilde becomes "n", and u-umlaut becomes "u".

This is useful for creating ASCII-safe versions of text, for search indexing where accent-insensitive matching is desired, or for generating URL slugs.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string accented = "café crème brûlée";
	string plain = accented.to_unaccented();
	alert("Unaccented", plain); // "cafe creme brulee"
	
	// Useful for search indexing
	string name = "José García";
	string searchable = name.to_unaccented().lowercase();
	alert("Searchable", searchable); // "jose garcia"
	
	// Works with various scripts
	string vietnamese = "Việt Nam";
	alert("Vietnamese", vietnamese.to_unaccented()); // "Viet Nam"
}
```
