# opSub, opMul, opDiv and opMod
Subtract, multiply or divide a var, or get the remainder of a division, with the operators -, *, / and %.

1. `T var::opSub(const T&in value) const;`
2. `T var::opMul(const T&in value) const;`
3. `T var::opDiv(const T&in value) const;`
4. `T var::opMod(const T&in value) const;`
5. `T var::opSubAssign(const T&in value);`
6. `T var::opMulAssign(const T&in value);`
7. `T var::opDivAssign(const T&in value);`
8. `T var::opModAssign(const T&in value);`

## Arguments:
* const T&in value: the right operand. T is one of int, uint, int16, uint16, int64, uint64, float or double. The remainder, opMod and opModAssign, is only available for the integer types.

## Returns:
T: the result, in the type of the right operand.

## Remarks:
The versions that end with Assign belong to the operators -=, *=, /= and %=, and also store the result in the var.

The var is converted to the type of the right operand before the calculation. So if v contains 10, `v / 4` is 2, while `v / 4.0` is 2.5.

An exception is thrown if the content of the var can't be converted to a number. Dividing by zero throws one too if the right operand is an integer.

The var must be on the left side of the operator, and there are no versions for two vars. Convert one of them: `a - int(b)`.

## Example:
```NVGT
void main() {
	var v = 10;
	alert("Difference", v - 3); // 7
	alert("Product", v * 2.5); // 25
	alert("Quotients", (v / 4) + " and " + (v / 4.0)); // 2 and 2.5
	alert("Remainder", v % 3); // 1
	v *= 2;
	v -= 5;
	alert("New value", int(v)); // 15
}
```
