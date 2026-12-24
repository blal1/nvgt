# opCmp
Compare two var values.

`int var::opCmp(const var&in other) const;`

## Returns:
int: -1 if this var is less than other, 0 if equal, 1 if greater.

## Remarks:
Comparison between vars uses the underlying values. If the left var contains a string, the values are compared as text, even if the right one is a number. A var containing "10" is therefore less than one containing 9. Convert both to numbers first if this isn't what you want.

An empty var compares as equal to anything, so check the empty property before you compare.

This operator enables use of `<`, `>`, `<=`, `>=` operators between var values.

## Example:
```NVGT
void main() {
	var a = 10;
	var b = 20;
	var c = 10;
	
	alert("a < b", a < b ? "yes" : "no");
	alert("a > b", a > b ? "yes" : "no");
	alert("a == c", a == c ? "yes" : "no");
	
	// String comparison
	var s1 = "apple";
	var s2 = "banana";
	alert("apple < banana", s1 < s2 ? "yes" : "no");
}
```
