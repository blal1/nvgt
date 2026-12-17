# is_integer
Check if the var contains an integer value.

`const bool is_integer { get; }`

## Remarks:
Returns true if the var holds any integer type (int, uint, int64, uint64, int16, uint16).

## Example:
```NVGT
void main() {
	var v1 = 42;
	var v2 = 3.14;
	var v3 = "hello";
	
	alert("42 is integer", v1.is_integer ? "yes" : "no");
	alert("3.14 is integer", v2.is_integer ? "yes" : "no");
	alert("'hello' is integer", v3.is_integer ? "yes" : "no");
}
```
