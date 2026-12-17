# is_numeric
Check if the var contains a numeric value.

`const bool is_numeric { get; }`

## Remarks:
Returns true if the var holds any numeric type, including integers and floating-point numbers.

## Example:
```NVGT
void main() {
	var v1 = 42;
	var v2 = 3.14;
	var v3 = "hello";
	var v4 = true;
	
	alert("42 is numeric", v1.is_numeric ? "yes" : "no");
	alert("3.14 is numeric", v2.is_numeric ? "yes" : "no");
	alert("'hello' is numeric", v3.is_numeric ? "yes" : "no");
	alert("true is numeric", v4.is_numeric ? "yes" : "no");
}
```
