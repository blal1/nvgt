# is_nfkd
Checks whether a string is in the normalization form NFKD.

`bool string::is_nfkd() const;`

## Returns:
bool: true if the string is in NFKD, which means that to_nfkd() would not change it, false otherwise.

## Remarks:
See to_nfkd() for what this form is.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("fi".is_nfkd()); // true
	println("\uFB01".is_nfkd()); // false, f and i joined into a single character
}
```
