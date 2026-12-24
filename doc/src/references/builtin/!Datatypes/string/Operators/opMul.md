# opMul
Repeats a string.

1. `string string::opMul(uint count) const;`
2. `string& string::opMulAssign(uint count);`

## Arguments:
* uint count: how often the string should appear in the result. With 0, the result is an empty string.

## Returns:
1. string: a new string that contains this one count times.
2. string&: a reference to this string, which has been replaced by the result.

## Remarks:
The first version is called with the * operator, the second one with *=. The string must be on the left side: `3 * "ha"` doesn't compile.

## Example:
```NVGT
void main() {
	alert("Laughter", "ha" * 3); // hahaha
	string line = "-";
	line *= 10;
	alert("Line length", line.length()); // 10
}
```
