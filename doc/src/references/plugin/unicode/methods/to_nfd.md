# to_nfd
Converts a string to Unicode Normalization Form D (NFD), the canonical decomposed form.

`string string.to_nfd();`

## Return Value:
A new string normalized to NFD form.

## Remarks:
NFD (Normalization Form Canonical Decomposition) converts a string to its canonical decomposed form. This means precomposed characters like e-acute become "e" followed by a combining acute accent. NFD is useful for text processing where you need to examine or manipulate individual combining marks.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Precomposed e-acute
	string composed = "é";
	
	// Convert to decomposed form
	string decomposed = composed.to_nfd();
	
	// Now it's e + combining acute
	alert("Length", "Composed: " + composed.length() + " bytes, Decomposed: " + decomposed.length() + " bytes");
	
	// Useful for stripping accents (combined with to_unaccented)
	// or for detailed text analysis
	string text = "café";
	string nfd = text.to_nfd();
	alert("NFD", "Original: " + text + ", NFD form has " + nfd.length() + " bytes");
}
```
