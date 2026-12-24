# unescape
Meant to convert escape sequences in a string back to their original characters. It currently doesn't do so, see the remarks.

`string string::unescape() const;`

## Returns:
string: a new string.

## Remarks:
This method should be the inverse of `escape()`, turning for example a backslash followed by the letter n into a line break. In the current version of NVGT, it contains a bug and escapes the string once more instead, so the result has even more backslashes than before.

Until this is fixed, replace the sequences that you need yourself. The example does this for line breaks, tabs, and backslashes. It first puts a character that doesn't occur in the text in the place of each double backslash, so that the text `\\n` isn't mistaken for a line break.

## Example:
```NVGT
string restore(const string&in text) {
	string result = text.replace("\\\\", "\x01");
	result.replace_this("\\n", "\n");
	result.replace_this("\\t", "\t");
	result.replace_this("\x01", "\\");
	return result;
}

void main() {
	string original = "First line\nSecond line, C:\\new";
	string escaped = original.escape();
	alert("Escaped", escaped);
	alert("Is it restored?", restore(escaped) == original); // true
}
```
