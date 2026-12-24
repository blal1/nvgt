# compare
Compares 2 strings by the numbers of their characters.

`int string::compare(const string& other, const bool case_sensitive) const;`

## Arguments:
* const string& other: the string to compare with.
* const bool case_sensitive: whether upper and lower case letters are different.

## Returns:
int: a negative number if this string comes before the other one, 0 if they are equal, or a positive number if this string comes after the other one.

## Remarks:
The order is that of the character numbers in Unicode, in which all capital English letters come before the small ones, and accented letters come after z. To sort text for people to read, use collate().

If case_sensitive is false, both strings are case-folded first, see casefold().

The same letter can be written in several ways in Unicode, for example é as a single character or as an e followed by an accent. This method treats these as different. Use to_nfc() on both strings first if that matters.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("apple".compare("banana", true) < 0); // true
	println("apple".compare("Apple", true) == 0); // false
	println("apple".compare("Apple", false) == 0); // true
}
```
