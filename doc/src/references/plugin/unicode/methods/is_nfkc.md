# is_nfkc
Checks whether a string is in the normalization form NFKC.

`bool string::is_nfkc() const;`

## Returns:
bool: true if the string is in NFKC, which means that to_nfkc() would not change it, false otherwise.

## Remarks:
See to_nfkc() for what this form is.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("ABC".is_nfkc()); // true
	println("\uFF21\uFF22\uFF23".is_nfkc()); // false, wide forms of A, B and C
}
```
