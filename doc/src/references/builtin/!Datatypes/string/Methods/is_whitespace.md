# is_whitespace
Check if the string contains only whitespace, such as spaces, tabs and line breaks.

`bool string::is_whitespace(const string&in encoding = "") const;`

## Arguments:
* const string&in encoding = "": the name of the encoding of the string, such as "windows-1252". An empty string means UTF-8.

## Returns:
bool: true if every character in the string is whitespace, false otherwise. Returns false for empty strings.

## Remarks:
Spaces, tabs, line breaks, vertical tabs and form feeds are accepted, as are the other space characters of Unicode, for example the non-breaking space.

To find out whether the user has typed anything meaningful, also check for an empty string: `text.empty() or text.is_whitespace()`.

## Example:
```NVGT
void main() {
	string spaces = "   ";
	string mixed = "  hello  ";
	string tabs = " \t\n";
	alert("Spaces only", spaces.is_whitespace()); // true
	alert("Mixed", mixed.is_whitespace()); // false
	alert("Tabs and line breaks", tabs.is_whitespace()); // true
	alert("Empty", "".is_whitespace()); // false
}
```
