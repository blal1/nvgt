# opAddAssign
Add a value to a var and store the result in it, using the += operator.

`T var::opAddAssign(const T&in value);`

## Arguments:
* const T&in value: the value to add. T is one of int, uint, int16, uint16, int64, uint64, float, double, bool or string.

## Returns:
T: the new value of the var.

## Remarks:
The var's value is converted to the type of the operand for the operation, and keeps this type afterwards. See opAdd for details.

## Example:
```NVGT
void main() {
	var v = 10;
	v += 5;
	alert("After += 5", int(v));
	
	var s = "Hello";
	s += ", World!";
	alert("After string +=", string(s));
}
```
