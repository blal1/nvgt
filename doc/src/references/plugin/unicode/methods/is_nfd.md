# is_nfd
Checks whether a string is in the normalization form NFD.

`bool string::is_nfd() const;`

## Returns:
bool: true if the string is in NFD, which means that to_nfd() would not change it, false otherwise.

## Remarks:
See to_nfd() for what this form is.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("e\u0301".is_nfd()); // true, an e followed by an accent
	println("\u00E9".is_nfd()); // false, é as a single character
}
```
