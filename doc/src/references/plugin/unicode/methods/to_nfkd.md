# to_nfkd
Converts a string to the normalization form NFKD, which splits accented letters and replaces special forms of characters with the usual ones.

`string string::to_nfkd() const;`

## Returns:
string: the string in NFKD.

## Remarks:
This makes the same replacements as to_nfkc(), but leaves accents separate from their letters like to_nfd().

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("\u00B2\u00B3".to_nfkd()); // 23, from superscript digits
	println("\u01C4".to_nfkd().length()); // 4 bytes: D, Z and a caron, from a single character
}
```
