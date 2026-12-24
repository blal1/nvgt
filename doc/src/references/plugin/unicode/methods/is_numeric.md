# is_numeric
Checks whether a string begins with a digit or another character that stands for a number.

`bool string::is_numeric() const;`

## Returns:
bool: true if the first character belongs to one of the number categories (ND, NL and NO), false otherwise.

## Remarks:
This includes the digits of all scripts, as well as fractions, superscript digits and Roman numerals that are characters of their own. NVGT can't convert most of these to a number, so to check whether text can be converted, use the is_digits() method of the string class.

Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns false.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("5".is_numeric()); // true
	println("A".is_numeric()); // false
	println("٥".is_numeric()); // true, the Arabic digit 5
	println("½".is_numeric()); // true
}
```
