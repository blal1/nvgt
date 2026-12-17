# utf8prev
Get the byte offset of the previous UTF-8 character before a given position.

`int utf8prev(const string&in text, int cursor);`

## Arguments:
* const string&in text: the UTF-8 encoded string.
* int cursor: the current byte position in the string.

## Returns:
int: the byte offset of the start of the previous character, or cursor - 1 if cursor is out of range or at position 0.

## Remarks:
UTF-8 is a variable-width encoding where characters can be 1 to 4 bytes long. This function correctly moves back to the start of the previous UTF-8 character, regardless of its byte length.

This function skips over UTF-8 continuation bytes (bytes with the pattern 10xxxxxx) to find the start of the previous character.

This is essential for correctly navigating backwards through UTF-8 strings, such as when implementing cursor movement in a text editor.

## Example:
```NVGT
void main() {
	string text = "Hello, \xE4\xB8\x96\xE7\x95\x8C!"; // "Hello, 世界!" in UTF-8
	
	// Navigate backwards from the end
	int pos = text.length();
	while (pos > 0) {
		int prev = utf8prev(text, pos);
		string ch = text.substr(prev, pos - prev);
		alert("Character", ch + " at byte " + prev);
		pos = prev;
	}
}
```
