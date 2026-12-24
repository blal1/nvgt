# general_category
The categories that Unicode divides all characters into. The `general_category()` method of the string class returns the one of the first character in a string.

## Values
The names are the abbreviations that the Unicode standard uses, in capital letters. Write them with the namespace, for example `unicode::LU`.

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
* `CS`: Other, surrogate (reserved for UTF-16, never returned)
* `CO`: Other, private use
* `CN`: Other, not assigned (reserved numbers and noncharacters)

## Example:
```NVGT
#pragma console
#pragma plugin unicode

string describe(const string&in character) {
	unicode::general_category category = character.general_category();
	if (category == unicode::LU) return "uppercase letter";
	if (category == unicode::LL) return "lowercase letter";
	if (category == unicode::ND) return "digit";
	if (category == unicode::ZS) return "space";
	if (category == unicode::SC) return "currency symbol";
	return "something else";
}

void main() {
	string[] characters = {"A", "é", "9", " ", "$", "?"};
	for (uint i = 0; i < characters.length(); i++) println(characters[i] + ": " + describe(characters[i]));
}
```
