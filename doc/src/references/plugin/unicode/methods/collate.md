# collate
Compares two strings using Unicode collation rules for locale-aware sorting.

`int string.collate(const string& other, const bool case_sensitive);`

## Arguments:
* const string& other: the string to compare against.
* const bool case_sensitive: if true, collation is case-sensitive; if false, collation ignores case differences.

## Return Value:
* A negative integer if this string should sort before the other string.
* Zero if the strings are equal for collation purposes.
* A positive integer if this string should sort after the other string.

## Remarks:
Collation provides linguistically appropriate sorting order, which may differ from simple codepoint comparison. For example, accented characters sort near their base characters, and certain character combinations may be treated as single units.

Use `compare()` for simple lexicographic comparison, and `collate()` when you need proper sorting order for display to users.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	// Collation handles accented characters appropriately
	string a = "cafe";
	string b = "café"; // cafe with accent
	string c = "caff";
	
	// In collation order, cafe and caf'e sort near each other
	int ab = a.collate(b, true);
	int bc = b.collate(c, true);
	
	alert("Collation", "cafe vs café: " + ab + ", café vs caff: " + bc);
	
	// Case-insensitive collation
	string x = "Apple";
	string y = "apple";
	if (x.collate(y, false) == 0)
		alert("Collate", "Apple and apple collate equally (case-insensitive)");
}
```
