# to_nfc
Converts a string to the normalization form NFC, in which accented letters are single characters where possible.

`string string::to_nfc() const;`

## Returns:
string: the string in NFC.

## Remarks:
Unicode can represent the same text in several ways. For example, é is either a single character, or an e followed by a combining accent. Both look and sound the same, but the == operator treats them as different. Normalize text from different sources to the same form before you compare it or use it as a key.

NFC is the usual form for storing and exchanging text, and what most keyboards produce.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	string composed = "caf\u00E9"; // é as a single character
	string decomposed = "cafe\u0301"; // e followed by an accent
	println(composed == decomposed); // false
	println(composed.to_nfc() == decomposed.to_nfc()); // true
}
```
