# to_nfkd
Converts a string to Unicode Normalization Form KD (NFKD), the compatibility decomposed form.

`string string.to_nfkd();`

## Return Value:
A new string normalized to NFKD form.

## Remarks:
NFKD (Normalization Form Compatibility Decomposition) performs compatibility decomposition, breaking down both canonical and compatibility equivalents into their base forms. Like NFKC, it normalizes ligatures, fullwidth characters, and other compatibility variants, but leaves combining characters in decomposed form.

This is useful when you need maximum decomposition for detailed text processing.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Superscript characters
	string superscript = "²³"; // Superscript 2 and 3
	alert("NFKD", "Superscripts normalized: " + superscript.to_nfkd());
	
	// Accented character with compatibility decomposition
	string text = "Ǆ"; // DZ with caron (single codepoint)
	string nfkd = text.to_nfkd();
	alert("NFKD", "DZ-caron decomposed to " + nfkd.length() + " bytes");
}
```
