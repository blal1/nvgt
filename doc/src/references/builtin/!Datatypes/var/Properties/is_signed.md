# is_signed
Check if the var contains a signed numeric value.

`const bool is_signed { get; }`

## Remarks:
Returns true if the var holds a signed numeric type (int, int64, int16, float, double). Returns false for unsigned integers and non-numeric types.

## Example:
```NVGT
void main() {
	var v1 = -42;
	var v2 = uint(42);
	var v3 = 3.14;
	
	alert("-42 is signed", v1.is_signed ? "yes" : "no");
	alert("uint(42) is signed", v2.is_signed ? "yes" : "no");
	alert("3.14 is signed", v3.is_signed ? "yes" : "no");
}
```
