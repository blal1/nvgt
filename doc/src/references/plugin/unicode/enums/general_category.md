# general_category
The `unicode::general_category` enum represents the Unicode General Category of a character. Use `string.general_category()` to obtain this value for the first codepoint in a string.

## Values
The enum values follow the standard Unicode two-letter category abbreviations:

### Letters (L)
* `LU`: Letter, uppercase (e.g., A, B, C)
* `LL`: Letter, lowercase (e.g., a, b, c)
* `LT`: Letter, titlecase (e.g., the first character of certain digraphs)
* `LM`: Letter, modifier (e.g., superscript letters)
* `LO`: Letter, other (e.g., ideographs, syllabic characters)

### Marks (M)
* `MN`: Mark, nonspacing (e.g., combining accents)
* `MC`: Mark, spacing combining
* `ME`: Mark, enclosing

### Numbers (N)
* `ND`: Number, decimal digit (0-9 and equivalents in other scripts)
* `NL`: Number, letter (e.g., Roman numerals)
* `NO`: Number, other (e.g., fractions, superscript digits)

### Punctuation (P)
* `PC`: Punctuation, connector (e.g., underscore)
* `PD`: Punctuation, dash
* `PS`: Punctuation, open (e.g., opening parenthesis)
* `PE`: Punctuation, close (e.g., closing parenthesis)
* `PI`: Punctuation, initial quote
* `PF`: Punctuation, final quote
* `PO`: Punctuation, other

### Symbols (S)
* `SM`: Symbol, math
* `SC`: Symbol, currency
* `SK`: Symbol, modifier
* `SO`: Symbol, other

### Separators (Z)
* `ZS`: Separator, space
* `ZL`: Separator, line
* `ZP`: Separator, paragraph

### Other (C)
* `CC`: Other, control (e.g., tab, newline)
* `CF`: Other, format (e.g., zero-width joiner)
* `CS`: Other, surrogate (reserved for UTF-16)
* `CO`: Other, private use
* `CN`: Other, not assigned (unassigned codepoints)

## Example
```nvgt
#pragma plugin unicode
void main() {
	unicode::general_category cat = "A".general_category();
	string description;
	if (cat == unicode::LU) description = "Uppercase letter";
	else if (cat == unicode::LL) description = "Lowercase letter";
	else if (cat == unicode::ND) description = "Decimal digit";
	else if (cat == unicode::ZS) description = "Space separator";
	else if (cat == unicode::CC) description = "Control character";
	else description = "Other category";
	alert("Category", description);
	
	// Check various characters
	alert("9 category", ("9".general_category() == unicode::ND) ? "Digit" : "Not digit");
	alert("Space category", (" ".general_category() == unicode::ZS) ? "Space" : "Not space");
	alert("$ category", ("$".general_category() == unicode::SC) ? "Currency" : "Not currency");
}
```
