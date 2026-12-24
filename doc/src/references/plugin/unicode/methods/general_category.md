# general_category
Finds out what kind of character a string begins with.

`unicode::general_category string::general_category() const;`

## Returns:
unicode::general_category: the category of the first character, see the documentation of the enum.

## Remarks:
Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns unicode::CC.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".general_category() == unicode::LU); // true, an uppercase letter
	println("5".general_category() == unicode::ND); // true, a digit
	println("!".general_category() == unicode::PO); // true, punctuation
	println("$".general_category() == unicode::SC); // true, a currency symbol
}
```
