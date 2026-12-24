# opCmp and opEquals
Compare two var values, using the operators <, >, <=, >=, == and !=.

1. `int var::opCmp(const var&in other) const;`
2. `bool var::opEquals(const var&in other) const;`

## Arguments:
* const var&in other: the var to compare with. A number, string or boolean is converted to a var automatically.

## Returns:
1. int: -1 if this var is less than the other one, 0 if both are equal, 1 if it is greater.
2. bool: true if both are equal.

## Remarks:
Comparison between vars uses the underlying values. If the left var contains a string, the values are compared as text, even if the right one is a number. A var containing "10" is therefore less than one containing 9. Convert both to numbers first if this isn't what you want.

If the right var contains a string, == compares the values as text.

With ==, an empty var is only equal to another empty one. The order given by opCmp however treats an empty var as equal to anything, so that `<=` and `>=` are true. Check the empty property before you use these.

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
