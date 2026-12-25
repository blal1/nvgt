# split
Split text by the regular expression pattern and capture groups.

1. `string[]@ regexp::split(const string&in text, uint64 offset = 0) const;`
2. `string[]@ regexp::split(const string&in text, uint64 offset, int options) const;`

## Arguments:
* const string&in text: the text to split.
* uint64 offset: position in the text to start (default: 0).
* int options (2): regex matching options.

## Returns:
string[]@: an array containing the overall match followed by any captured groups, or an empty array if no match.

## Remarks:
An exception is thrown if the offset is greater than the length of the text.

Unlike typical split functions that use the pattern as a delimiter, this method returns the matched portions. The first element is the entire match, followed by each captured group in parentheses. This is useful for parsing structured text.

## Example:
```NVGT
void main() {
	regexp re("(\\d{4})-(\\d{2})-(\\d{2})");
	string date = "Today is 2024-03-15 and tomorrow...";
	string[]@ parts = re.split(date);
	if (parts.length() > 0) {
		alert("Full match", parts[0]); // 2024-03-15
		alert("Year", parts[1]); // 2024
		alert("Month", parts[2]); // 03
		alert("Day", parts[3]); // 15
	}
}
```
