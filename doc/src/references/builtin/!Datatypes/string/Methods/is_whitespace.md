# is_whitespace
Check if the string contains only whitespace characters.

`bool string::is_whitespace(const string&in encoding = "");`

## Arguments:
* const string&in encoding: the text encoding to use when iterating characters (defaults to UTF-8).

## Returns:
bool: true if every character in the string is a whitespace character (space, tab, newline, etc.), false otherwise. Returns false for empty strings.

## Remarks:
This method checks whether all characters in the string are Unicode whitespace characters. This includes spaces, tabs, newlines, carriage returns, and other whitespace defined by Unicode. The optional encoding parameter allows checking strings in different encodings.

## Example:
```nvgt
void main() {
	string spaces = "   \t\n";
	string mixed = "  hello  ";
	string empty = "";
	
	alert("Spaces only", spaces.is_whitespace() ? "Yes" : "No"); // Yes
	alert("Mixed", mixed.is_whitespace() ? "Yes" : "No"); // No
	alert("Empty", empty.is_whitespace() ? "Yes" : "No"); // No
}
```
