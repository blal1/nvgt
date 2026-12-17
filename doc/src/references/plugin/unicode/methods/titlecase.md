# titlecase
Converts a string to titlecase, capitalizing the first letter of each word.

`string string.titlecase();`

`string string.titlecase(const string& locale);`

## Arguments (locale overload):
* const string& locale: a locale identifier (e.g., "nl" for Dutch) for language-specific titlecasing rules.

## Return Value:
A new string with the first character of each word converted to titlecase and remaining characters converted to lowercase.

## Remarks:
Titlecase differs from simply uppercasing the first letter of each word. Some characters have distinct titlecase forms, such as certain ligatures where only the first component should be capitalized. The locale-aware overload applies language-specific rules; for example, Dutch has special handling for the "ij" digraph.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string text = "hello world";
	alert("Titlecase", text.titlecase()); // "Hello World"
	
	string sentence = "THE QUICK BROWN FOX";
	alert("Titlecase", sentence.titlecase()); // "The Quick Brown Fox"
	
	// Dutch ij digraph (when available in font)
	string dutch = "ijsselmeer";
	alert("Dutch titlecase", dutch.titlecase("nl")); // May show special handling
}
```
