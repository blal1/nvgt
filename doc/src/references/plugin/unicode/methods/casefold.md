# casefold
Converts a string to a form in which strings that only differ in case are equal.

`string string::casefold() const;`

## Returns:
string: the case-folded string.

## Remarks:
Use this to compare strings regardless of case, for example to find out whether a name is taken. It is similar to lowercase(), but also makes letters equal whose case conversion isn't reversible. For example, the German letter ß becomes ss.

The result is meant for comparing, not for showing it to the user. If you only want to compare 2 strings once, compare() with case_sensitive set to false does this for you.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	string first = "Straße";
	string second = "STRASSE";
	if (first.casefold() == second.casefold()) println("These are the same word.");
}
```
