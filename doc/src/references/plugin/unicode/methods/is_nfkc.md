# is_nfkc
Checks if a string is already in Unicode Normalization Form KC (NFKC).

`bool string.is_nfkc();`

## Return Value:
True if the string is in NFKC form, false otherwise.

## Remarks:
This method checks whether a string is already normalized to NFKC without actually performing the normalization.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string regular = "ABC"; // Already NFKC
	string fullwidth = "ＡＢＣ"; // Fullwidth ABC (not NFKC)
	
	alert("Regular is NFKC?", regular.is_nfkc() ? "Yes" : "No"); // Yes
	alert("Fullwidth is NFKC?", fullwidth.is_nfkc() ? "Yes" : "No"); // No
}
```
