# compare
Compares two strings lexicographically using Unicode comparison rules.

`int string.compare(const string& other, const bool case_sensitive);`

## Arguments:
* const string& other: the string to compare against.
* const bool case_sensitive: if true, comparison is case-sensitive; if false, comparison ignores case differences.

## Return Value:
* A negative integer if this string comes before the other string.
* Zero if the strings are equal.
* A positive integer if this string comes after the other string.

## Remarks:
This method performs Unicode-aware string comparison. For case-insensitive comparison, it internally uses case folding, which correctly handles special cases like the German eszett.

For locale-aware sorting order (collation), use the `collate()` method instead.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	string a = "apple";
	string b = "banana";
	string c = "Apple";
	
	// Case-sensitive comparison
	int result = a.compare(b, true);
	if (result < 0)
		alert("Compare", "apple comes before banana");
	
	// Case-insensitive comparison
	result = a.compare(c, false);
	if (result == 0)
		alert("Compare", "apple and Apple are equal (case-insensitive)");
	
	// Case-sensitive comparison shows difference
	result = a.compare(c, true);
	if (result != 0)
		alert("Compare", "apple and Apple differ (case-sensitive)");
}
```
