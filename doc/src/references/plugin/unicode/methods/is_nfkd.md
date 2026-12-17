# is_nfkd
Checks if a string is already in Unicode Normalization Form KD (NFKD).

`bool string.is_nfkd();`

## Return Value:
True if the string is in NFKD form, false otherwise.

## Remarks:
This method checks whether a string is already normalized to NFKD without actually performing the normalization.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string plain = "abc"; // Already NFKD
	string ligature = "ﬁ"; // fi ligature (not NFKD)
	
	alert("Plain is NFKD?", plain.is_nfkd() ? "Yes" : "No"); // Yes
	alert("Ligature is NFKD?", ligature.is_nfkd() ? "Yes" : "No"); // No
}
```
