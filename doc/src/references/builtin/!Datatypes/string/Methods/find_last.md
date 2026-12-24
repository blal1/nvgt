# find_last
Find the position of a substring from within a string, searching right to left.

`int string::find_last(const string&in search, int start = -1) const;`

## Arguments:
* const string&in search: The string to search for.
* int start = -1: the last position at which the found text may begin. By default, the whole string is searched.

## Returns:
int: the position where the substring starts if found, or -1 otherwise.

## Remarks:
The methods find_last and rfind are identical. They return the position of the last occurrence, counted from the beginning of the string as usual.

## Example:
```NVGT
void main() {
	string path = "sounds/player/step.ogg";
	int slash = path.find_last("/"); // 13
	alert("File name", path.substr(slash + 1)); // step.ogg
}
```
