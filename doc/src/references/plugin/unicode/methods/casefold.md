# casefold
Converts a string to its case-folded form for case-insensitive comparison.

`string string.casefold();`

## Return Value:
A new string with all characters converted to their case-folded form.

## Remarks:
Case folding is similar to lowercase conversion but designed specifically for case-insensitive string comparison. It handles special cases like the German sharp s (eszett), which casefolds to "ss". Two strings that differ only in case will have identical case-folded forms.

This is the recommended way to compare strings case-insensitively: casefold both strings and compare the results with `==`.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string a = "Hello World";
	string b = "HELLO WORLD";
	string c = "hello world";
	
	// All casefold to the same result
	if (a.casefold() == b.casefold() && b.casefold() == c.casefold())
		alert("Match", "All strings match case-insensitively!");
	
	// German eszett casefolds to "ss"
	string german1 = "Straße"; // With eszett
	string german2 = "Strasse"; // With double s
	if (german1.casefold() == german2.casefold())
		alert("German", "Eszett and ss match when casefolded!");
}
```
