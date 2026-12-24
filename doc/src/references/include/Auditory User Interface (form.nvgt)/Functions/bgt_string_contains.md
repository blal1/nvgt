# bgt_string_contains
Finds the nth occurrence of a string in another one, like the `string_contains` function of BGT.

`int bgt_string_contains(const string&in str, const string&in search, int occurance = 1);`

## Arguments:
* const string&in str: the string to search in.
* const string&in search: the string to look for.
* int occurance = 1: which occurrence to find, starting from 1.

## Returns:
int: the byte offset at which the occurrence begins, or -1 if there aren't that many.

## Remarks:
The `find` method of strings takes an offset to begin from instead of a number of occurrences.

## Example
```NVGT
#include "form.nvgt"

void main() {
	string text = "one two one two";
	alert("Result", bgt_string_contains(text, "two") + " and " + bgt_string_contains(text, "two", 2)); // 4 and 12.
}
```
