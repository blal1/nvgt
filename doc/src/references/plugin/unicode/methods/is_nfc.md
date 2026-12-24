# is_nfc
Checks whether a string is in the normalization form NFC.

`bool string::is_nfc() const;`

## Returns:
bool: true if the string is in NFC, which means that to_nfc() would not change it, false otherwise.

## Remarks:
See to_nfc() for what this form is.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("\u00E9".is_nfc()); // true, é as a single character
	println("e\u0301".is_nfc()); // false, an e followed by an accent
}
```
