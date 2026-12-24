# utf8next
Get the byte offset of the next UTF-8 character after a given position.

`int utf8next(const string&in text, int cursor);`

## Arguments:
* const string&in text: the UTF-8 encoded string.
* int cursor: the current byte position in the string.

## Returns:
int: the byte offset of the next character. If the cursor is at the end or past it, cursor + 1. If it is negative, cursor - 1.

## Remarks:
UTF-8 is a variable-width encoding where characters can be 1 to 4 bytes long. This function correctly advances past a UTF-8 character, regardless of its byte length.

This is essential for correctly iterating through UTF-8 strings that may contain multibyte characters (such as non-ASCII letters, emoji, or characters from non-Latin scripts).

The cursor must be at the beginning of a character. Starting from position 0 and repeatedly calling utf8next allows you to iterate through all characters in a UTF-8 string.

## Example:
```NVGT
void main() {
	string text = "Hello, \xE4\xB8\x96\xE7\x95\x8C!"; // "Hello, 世界!" in UTF-8

	// Iterate through each character
	int pos = 0;
	int char_count = 0;
	while (pos < int(text.length())) {
		int next = utf8next(text, pos);
		string ch = text.substr(pos, next - pos);
		alert("Character " + char_count, ch + " (" + (next - pos) + " bytes)");
		pos = next;
		char_count++;
	}
	alert("Total characters", char_count);
}
```
