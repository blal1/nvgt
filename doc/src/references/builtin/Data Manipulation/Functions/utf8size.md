# utf8size
Get the byte length of a UTF-8 character from its first byte.

`int utf8size(const string&in character);`

## Arguments:
* const string&in character: a string whose first byte determines the UTF-8 character size.

## Returns:
int: the number of bytes in the UTF-8 character (1-4), or 0 if the string is empty.

## Remarks:
UTF-8 encodes characters using 1 to 4 bytes:
* 1 byte: ASCII characters (0x00-0x7F)
* 2 bytes: Latin, Greek, Cyrillic, Arabic, Hebrew, etc.
* 3 bytes: Chinese, Japanese, Korean, and other scripts
* 4 bytes: Emoji, rare characters, historic scripts

This function examines the first byte of the input string to determine how many bytes the UTF-8 character occupies. This is useful for extracting individual characters from a UTF-8 string.

If the first byte appears to be a UTF-8 continuation byte (indicating the string starts in the middle of a character), the function returns 1.

## Example:
```NVGT
void main() {
	// ASCII character (1 byte)
	alert("'A' size", utf8size("A") + " byte");
	
	// Latin extended (2 bytes)
	alert("'\xC3\xA9' (e-acute) size", utf8size("\xC3\xA9") + " bytes");
	
	// Chinese character (3 bytes)
	alert("'\xE4\xB8\xAD' (zhong) size", utf8size("\xE4\xB8\xAD") + " bytes");
	
	// Emoji (4 bytes)
	alert("Emoji size", utf8size("\xF0\x9F\x98\x80") + " bytes");
}
```
