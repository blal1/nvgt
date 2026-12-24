# escape_unicode
Whether stringify replaces the characters that are not ASCII with escape sequences. Defaults to false.

`bool json_object::escape_unicode;`

## Remarks:
If this is false, a letter such as é is written as it is, in UTF-8, and only the characters that JSON requires are escaped, such as quotes and line breaks. If it is true, it is written as `\u00E9`, so the text only contains ASCII characters. Both mean the same thing to any program that reads JSON, so you only need this for text that goes through something that doesn't handle UTF-8.

## Example:
```NVGT
void main() {
	json_object j = {{"place", "caf\u00e9"}};
	alert("Not escaped", j.stringify()); // Displays {"place":"café"}
	j.escape_unicode = true;
	alert("Escaped", j.stringify()); // Displays {"place":"caf\u00E9"}
}
```
