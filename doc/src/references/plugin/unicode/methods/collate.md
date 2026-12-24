# collate
Compares 2 strings in an order that suits lists for people to read.

`int string::collate(const string& other, const bool case_sensitive) const;`

## Arguments:
* const string& other: the string to compare with.
* const bool case_sensitive: whether upper and lower case letters are different.

## Returns:
int: a negative number if this string comes before the other one, 0 if they are equal, or a positive number if this string comes after the other one.

## Remarks:
The strings are compared letter by letter. A capital letter comes directly after the small one, and accented letters come directly after the same letter without an accent, so é is between e and f. As this decides at the first letter that differs, "Zoo" comes after "zebra" if case_sensitive is true. To sort a list for people to read, false is usually better.

The order is the same for all languages. Rules of individual languages, such as those that put some accented letters after z, are not applied.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

bool by_collation(const string&in a, const string&in b) {
	return a.collate(b, false) < 0;
}

void main() {
	string[] words = {"zebra", "Zoo", "éclair", "egg", "fox", "Apple"};
	words.sort(by_collation);
	println(join(words, ", ")); // Apple, egg, éclair, fox, zebra, Zoo
}
```
