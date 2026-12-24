# opAdd
Add a value to the content of a var, using the + operator.

`T var::opAdd(const T&in value) const;`

## Arguments:
* const T&in value: the right operand. T is one of int, uint, int16, uint16, int64, uint64, float, double, bool or string.

## Returns:
T: the sum of the var's value and the operand, in the type of the operand.

## Remarks:
The var's value is converted to the type of the right operand before the addition. Two strings are joined. With a bool, the result is true if at least one of the two is true.

As a result, `v + 1` cuts off the fraction of a var that contains 0.5. Write `v + 1.0` to keep it.

The var itself isn't changed.

## Example:
```NVGT
void main() {
	var v = 10;
	
	int result_int = v + 5;
	alert("v + 5 (int)", result_int);
	
	double result_double = v + 2.5;
	alert("v + 2.5 (double)", result_double);
	
	var s = "Hello, ";
	string result_str = s + "World!";
	alert("String concatenation", result_str);
}
```
