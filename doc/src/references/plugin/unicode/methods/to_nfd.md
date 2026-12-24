# to_nfd
Converts a string to the normalization form NFD, in which accented letters are split into the letter and its accents.

`string string::to_nfd() const;`

## Returns:
string: the string in NFD.

## Remarks:
This is the opposite of to_nfc(). It is useful if you want to examine or remove accents yourself. To just remove them, use to_unaccented().

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	string composed = "\u00E9"; // é as a single character
	println(composed.length()); // 2 bytes
	println(composed.to_nfd().length()); // 3 bytes, the e and its accent
}
```
