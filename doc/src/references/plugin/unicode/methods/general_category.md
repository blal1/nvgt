# general_category
Returns the Unicode General Category of the first codepoint in a string.

`unicode::general_category string.general_category();`

## Return Value:
A `unicode::general_category` enum value representing the character's category.

## Remarks:
This method examines only the first Unicode codepoint in the string and returns its general category according to the Unicode standard. The general category classifies characters into groups like uppercase letters (LU), lowercase letters (LL), decimal digits (ND), punctuation, symbols, etc.

See the `unicode::general_category` enum documentation for a complete list of category values.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Letters
	unicode::general_category upper = "A".general_category();
	unicode::general_category lower = "a".general_category();
	alert("A category", upper == unicode::LU ? "Uppercase letter" : "Other");
	alert("a category", lower == unicode::LL ? "Lowercase letter" : "Other");
	
	// Numbers
	unicode::general_category digit = "5".general_category();
	alert("5 category", digit == unicode::ND ? "Decimal digit" : "Other");
	
	// Punctuation
	unicode::general_category punct = "!".general_category();
	alert("! category", punct == unicode::PO ? "Other punctuation" : "Other");
	
	// Symbols
	unicode::general_category currency = "$".general_category();
	alert("$ category", currency == unicode::SC ? "Currency symbol" : "Other");
}
```
