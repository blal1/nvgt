# is_string
Check if the var contains a string value.

`const bool is_string { get; }`

## Remarks:
Returns true if the var holds a string value.

## Example:
```NVGT
void main() {
	var v1 = "hello";
	var v2 = 42;
	var v3 = "";
	
	alert("'hello' is string", v1.is_string ? "yes" : "no");
	alert("42 is string", v2.is_string ? "yes" : "no");
	alert("'' (empty) is string", v3.is_string ? "yes" : "no");
}
```
