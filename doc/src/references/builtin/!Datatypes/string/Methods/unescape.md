# unescape
Convert escape sequences in a string back to their original characters.

`string string::unescape();`

## Returns:
string: a new string with escape sequences converted back to their original form.

## Remarks:
This method is the inverse of `escape()`. It converts escape sequences like `\n`, `\t`, `\\`, and Unicode escapes back to their actual character representations. This is useful when processing strings that contain escaped characters from JSON or other text formats.

## Example:
```nvgt
void main() {
	string escaped = "Hello\\nWorld\\tTest";
	string original = escaped.unescape();
	alert("Escaped", escaped);
	alert("Unescaped", original);
}
```
