# opCmp
Compare two var values.

`int var::opCmp(const var&in other) const;`

## Returns:
int: -1 if this var is less than other, 0 if equal, 1 if greater.

## Remarks:
Comparison between vars uses the underlying values. If the vars contain different types, they are converted to a common type for comparison.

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
