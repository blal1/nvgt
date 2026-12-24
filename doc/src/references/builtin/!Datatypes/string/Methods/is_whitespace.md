# is_whitespace
Check if the string contains only space characters.

`bool string::is_whitespace(const string&in encoding = "") const;`

## Arguments:
* const string&in encoding = "": the name of the encoding of the string, such as "windows-1252". An empty string means UTF-8.

## Returns:
bool: true if every character in the string is a space, false otherwise. Returns false for empty strings.

## Remarks:
Normal spaces and the other space characters of Unicode are accepted, for example the non-breaking space. Despite the name of the method, tabs and line breaks are not, so a string containing one of them returns false.

To find out whether a string contains nothing but spaces, tabs and line breaks, or nothing at all, remove them and look at what is left: `text.trim_whitespace().is_empty()`.

## Example:
```NVGT
void main() {
	string spaces = "   ";
	string mixed = "  hello  ";
	string tabs = " \t\n";
	alert("Spaces only", spaces.is_whitespace()); // true
	alert("Mixed", mixed.is_whitespace()); // false
	alert("With a tab", tabs.is_whitespace()); // false
	alert("Is it blank?", tabs.trim_whitespace().is_empty()); // true
}
```
