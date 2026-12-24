# unescape
Convert the escape sequences in a string back to the characters they stand for.

`string string::unescape() const;`

## Returns:
string: a new string.

## Remarks:
This method is the inverse of `escape()`, so a string that was escaped with either form of that method comes back as it was.

It converts these sequences, each of which begins with a backslash:
* `\\`, `\"`, `\'` and `\/`: the second character itself.
* `\n`, `\r`, `\t`, `\b`, `\f`, `\v` and `\a`: the line feed, carriage return, tab, backspace, form feed, vertical tab and bell characters.
* `\u` followed by up to 4 hexadecimal digits, or `\U` followed by up to 8: the Unicode character with that number. Two `\u` sequences that make up one character, as JSON writes emojis, are joined.

A backslash followed by anything else is left in the string, so text that contains stray backslashes doesn't cause an error.

This is useful when a string comes from a file or from user input, because the compiler only converts the escape sequences that are written in your script.

## Example:
```NVGT
void main() {
	string original = "First line\nSecond line, C:\\new";
	string escaped = original.escape();
	alert("Escaped", escaped);
	alert("Is it restored?", escaped.unescape() == original); // true
	// Turn what the user types into the character it stands for.
	string separator = input_box("Separator", "What separates the items? You can type \\t for a tab.");
	alert("Your items", join({"sword", "shield"}, separator.unescape()));
}
```
