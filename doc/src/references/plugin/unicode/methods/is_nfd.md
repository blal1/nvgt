# is_nfd
Checks if a string is already in Unicode Normalization Form D (NFD).

`bool string.is_nfd();`

## Return Value:
True if the string is in NFD form, false otherwise.

## Remarks:
This method checks whether a string is already normalized to NFD without actually performing the normalization.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string decomposed = "é"; // e + combining acute (NFD form)
	string composed = "é"; // Precomposed e-acute
	
	alert("Decomposed is NFD?", decomposed.is_nfd() ? "Yes" : "No"); // Yes
	alert("Composed is NFD?", composed.is_nfd() ? "Yes" : "No"); // No
}
```
