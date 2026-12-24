# find_first
Find the position of a substring from within a string.

`int string::find_first(const string&in search, uint start = 0) const;`

## Arguments:
* const string&in search: The string to search for.
* uint start = 0: The index to start searching from. If it is beyond the end of the string, nothing is found.

## Returns:
int: the position where the substring starts if found, or -1 otherwise.

## Remarks:
The methods find and find_first are identical. The search is case-sensitive. To ignore the case, convert both strings with lower first.

Position 0 is a valid result, so test for success with `> -1` or `>= 0`, not with `> 0`.

## Example:
```NVGT
void main() {
	string text = "one fish, two fish";
	int first = text.find_first("fish"); // 4
	int second = text.find_first("fish", first + 1); // 14
	alert("Positions", first + " and " + second);
	if (text.find_first("cat") < 0) alert("Cat", "There is no cat.");
}
```
