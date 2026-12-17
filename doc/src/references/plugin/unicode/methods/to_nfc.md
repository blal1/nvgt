# to_nfc
Converts a string to Unicode Normalization Form C (NFC), the canonical composed form.

`string string.to_nfc();`

## Return Value:
A new string normalized to NFC form.

## Remarks:
NFC (Normalization Form Canonical Composition) converts a string to its canonical composed form. This means combining sequences like "e" followed by a combining acute accent become a single precomposed character. NFC is the most commonly used normalization form and is recommended for text storage and interchange.

Two strings that look identical but have different internal representations (e.g., one using precomposed characters and another using combining characters) will become byte-identical after NFC normalization.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Decomposed form: e + combining acute accent
	string decomposed = "é";
	// Composed form: precomposed e-acute
	string composed = "é";
	
	// After NFC, both become the composed form
	string normalized = decomposed.to_nfc();
	if (normalized == composed)
		alert("NFC", "Decomposed form normalized to composed form!");
	
	// Useful for comparing user input
	string input1 = "café"; // Using precomposed
	string input2 = "café"; // Using combining mark
	if (input1.to_nfc() == input2.to_nfc())
		alert("Match", "Both inputs represent the same text!");
}
```
