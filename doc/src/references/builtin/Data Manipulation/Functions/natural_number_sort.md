# natural_number_sort
Compare two strings using natural number ordering for use in sorting.

`bool natural_number_sort(const string&in string1, const string&in string2);`

## Arguments:
* const string&in string1: the first string to compare.
* const string&in string2: the second string to compare.

## Returns:
bool: true if string1 should come before string2 in natural sort order.

## Remarks:
Natural number sorting treats numeric substrings as actual numbers rather than character sequences. This means "file10" comes after "file2" rather than before it (as would happen with standard alphabetical sorting).

This function is designed to be used as a comparison function for sorting arrays. It performs case-insensitive comparison for alphabetic characters.

The comparison rules are:
1. Digits always sort before non-digits when at the same position
2. Numeric sequences are compared by their numeric value
3. Non-numeric characters are compared case-insensitively

## Example:
```NVGT
void main() {
	string[] files = {"file1.txt", "file10.txt", "file2.txt", "file20.txt", "file3.txt"};
	
	// Standard sort (would give: file1, file10, file2, file20, file3)
	files.sort_callback(function(a, b) { return a < b; });
	alert("Standard sort", join(files, ", "));
	
	// Natural sort (gives: file1, file2, file3, file10, file20)
	files.sort_callback(natural_number_sort);
	string result = "";
	for (uint i = 0; i < files.length(); i++) {
		if (i > 0) result += ", ";
		result += files[i];
	}
	alert("Natural sort", result);
}
```
