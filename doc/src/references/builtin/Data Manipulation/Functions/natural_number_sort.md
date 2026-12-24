# natural_number_sort
Compare two strings using natural number ordering for use in sorting.

`bool natural_number_sort(const string&in string1, const string&in string2);`

## Arguments:
* const string&in string1: the first string to compare.
* const string&in string2: the second string to compare.

## Returns:
bool: true if string1 should come before string2, false if it should come after it or if both are equal.

## Remarks:
Natural number sorting treats numeric substrings as actual numbers rather than character sequences. This means "file10" comes after "file2" rather than before it (as would happen with standard alphabetical sorting).

You can pass this function directly to the sort method of an array of strings, as in the example.

The comparison rules are:
1. Digits always sort before non-digits when at the same position
2. Numeric sequences are compared by their numeric value
3. Non-numeric characters are compared case-insensitively

## Example:
```NVGT
void main() {
	string[] files = {"file1.txt", "file10.txt", "file2.txt", "file20.txt", "file3.txt"};
	files.sort_ascending();
	alert("Alphabetical order", join(files, ", ")); // file1, file10, file2, file20, file3.
	files.sort(natural_number_sort);
	alert("Natural order", join(files, ", ")); // file1, file2, file3, file10, file20.
}
```
