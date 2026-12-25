# extract
Extract the first matching substring from text.

1. `string regexp::extract(const string&in text, uint64 offset = 0) const;`
2. `string regexp::extract(const string&in text, uint64 offset, int options) const;`

## Arguments:
* const string&in text: the text to search.
* uint64 offset: position in the text to start searching (default: 0).
* int options (2): regex matching options.

## Returns:
string: the first matching substring, or an empty string if no match is found.

## Remarks:
An exception is thrown if the offset is greater than the length of the text.

This method finds the first match of the pattern in the text and returns the matched substring. If the pattern contains capturing groups, only the overall match is returned - use split() to get captured groups.

## Example:
```NVGT
void main() {
	regexp re("\\d+");
	string text = "There are 42 apples and 17 oranges";
	string first_number = re.extract(text);
	alert("First number", first_number); // 42
	// Extract starting from position 15:
	string second_number = re.extract(text, 15);
	alert("Second number", second_number); // 17
}
```
