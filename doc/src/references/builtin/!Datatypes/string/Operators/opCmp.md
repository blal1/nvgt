# opCmp
Compares two strings, which allows the operators <, <=, > and >=.

`int string::opCmp(const string&in other) const;`

## Arguments:
* const string&in other: the string to compare with.

## Returns:
int: -1 if this string comes before the other one, 1 if it comes after it, and 0 if both are equal.

## Remarks:
The strings are compared byte by byte. As a result, all English capital letters come before all small ones, and digits before letters. For an order that ignores the case, compare converted copies: `a.lower() < b.lower()`.

Numbers in strings are compared like any other text, so "10" comes before "9".

## Example:
```NVGT
void main() {
	alert("bat < cat", "bat" < "cat"); // true
	alert("cat < Bat", "cat" < "Bat"); // false
	alert("Ignoring the case", "cat".lower() < "Bat".lower()); // false
	alert("10 < 9 as text", "10" < "9"); // true
}
```
