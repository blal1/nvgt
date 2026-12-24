# to_nfkc
Converts a string to the normalization form NFKC, which also replaces special forms of characters with the usual ones.

`string string::to_nfkc() const;`

## Returns:
string: the string in NFKC.

## Remarks:
Like to_nfc(), this makes accented letters single characters where possible. In addition, characters that are only a variant of others are replaced by those, for example wide letters, superscript digits, Roman numerals and joined letters.

This is useful for searching and for comparing names. It loses information, as 2² becomes 22, so keep the original text for showing it.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("\uFF21\uFF22\uFF23".to_nfkc()); // ABC, from wide letters
	println("\u2163".to_nfkc()); // IV, from the Roman numeral 4
	println("\uFB01le".to_nfkc()); // file, from f and i joined into a single character
}
```
