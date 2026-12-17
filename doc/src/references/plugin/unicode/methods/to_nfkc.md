# to_nfkc
Converts a string to Unicode Normalization Form KC (NFKC), the compatibility composed form.

`string string.to_nfkc();`

## Return Value:
A new string normalized to NFKC form.

## Remarks:
NFKC (Normalization Form Compatibility Composition) performs compatibility decomposition followed by canonical composition. This normalizes not only canonical equivalents but also compatibility variants. For example, the ligature "fi" becomes "fi", fullwidth "A" becomes regular "A", and superscript digits become regular digits.

NFKC is useful for search and indexing where you want to match visually similar but technically different characters.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Fullwidth letters (common in CJK text)
	string fullwidth = "ＡＢＣ"; // Fullwidth ABC
	string normalized = fullwidth.to_nfkc();
	alert("NFKC", "Fullwidth ABC normalized to: " + normalized); // "ABC"
	
	// Roman numerals
	string roman = "ⅠⅡⅢ"; // Roman numerals I, II, III
	alert("Roman", "Roman numerals NFKC: " + roman.to_nfkc());
	
	// Useful for search matching
	string search_term = "file";
	string text_with_ligature = "the ﬁle is here"; // Contains fi ligature
	if (text_with_ligature.to_nfkc().find(search_term, false)[0] < text_with_ligature.length())
		alert("Found", "Found 'file' even with ligature!");
}
```
