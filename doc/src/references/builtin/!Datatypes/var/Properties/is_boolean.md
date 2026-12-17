# is_boolean
Check if the var contains a boolean value.

`const bool is_boolean { get; }`

## Remarks:
Returns true if the var holds a boolean value (true or false).

## Example:
```NVGT
void main() {
	var v1 = true;
	var v2 = 1;
	var v3 = "true";
	
	alert("true is boolean", v1.is_boolean ? "yes" : "no");
	alert("1 is boolean", v2.is_boolean ? "yes" : "no");
	alert("'true' is boolean", v3.is_boolean ? "yes" : "no");
}
```
