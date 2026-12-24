# find
Searches for text in a string, and tells where it begins and ends.

`uint64[]@ string::find(const string& needle, const bool case_sensitive) const;`

## Arguments:
* const string& needle: the text to search for.
* const bool case_sensitive: whether upper and lower case letters are different.

## Returns:
uint64[]@: an array of 2 positions. The first is where the match begins, and the second is just after its end. If the text was not found, both are 18446744073709551615, the highest value of a uint64.

## Remarks:
Positions are counted in bytes, as in the other methods of the string class, so you can give them to substr().

Use the end position rather than the length of the needle. If case_sensitive is false, the text that was found can have a different length, as STRASSE also finds Straße.

This only finds the first match. The string class has its own find method, which has other arguments and returns a single position. It remains available when this plugin is loaded.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	string text = "Hello World, hello universe!";
	uint64[]@ result = text.find("WORLD", false);
	if (result[0] < text.length()) {
		println("Found at " + result[0]); // 6
		println(text.substr(result[0], result[1] - result[0])); // World
	}
	@result = text.find("xyz", true);
	if (result[0] >= text.length()) println("xyz was not found.");
}
```
