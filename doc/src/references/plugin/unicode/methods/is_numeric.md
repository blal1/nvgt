# is_numeric
Checks if the first codepoint in a string is a numeric character.

`bool string.is_numeric();`

## Return Value:
True if the first codepoint is numeric, false otherwise.

## Remarks:
This method checks the Unicode Numeric property, which includes decimal digits (0-9), digit characters from other scripts (Arabic-Indic, Thai, etc.), and other numeric characters like fractions and Roman numerals.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("5 numeric?", "5".is_numeric() ? "Yes" : "No"); // Yes
	alert("0 numeric?", "0".is_numeric() ? "Yes" : "No"); // Yes
	alert("A numeric?", "A".is_numeric() ? "Yes" : "No"); // No
	
	// Numeric characters from other scripts
	alert("Arabic-Indic 5?", "٥".is_numeric() ? "Yes" : "No"); // Yes
	alert("Roman numeral V?", "Ⅴ".is_numeric() ? "Yes" : "No"); // Yes
	alert("Fraction 1/2?", "½".is_numeric() ? "Yes" : "No"); // Yes
}
```
