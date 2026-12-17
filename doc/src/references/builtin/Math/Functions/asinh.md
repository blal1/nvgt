# asinh
Returns the inverse hyperbolic sine (area hyperbolic sine) of a value.

```NVGT
float asinh(float x);
double asinh(double x);
```

## Arguments
* float/double x: the value whose inverse hyperbolic sine is to be calculated.

## Returns
float/double: the inverse hyperbolic sine of the value.

## Remarks
The inverse hyperbolic sine is the inverse of the hyperbolic sine function: if y = sinh(x), then x = asinh(y).

Unlike the inverse sine function (asin), asinh is defined for all real numbers and has no domain restrictions.

Mathematically, asinh(x) = ln(x + sqrt(x^2 + 1)).

Special cases:
* asinh(0) = 0
* asinh(infinity) = infinity
* asinh(-infinity) = -infinity
* asinh(NaN) = NaN

## Example
```NVGT
void main() {
	double value = sinh(2.0); // sinh(2) is about 3.627
	double result = asinh(value);
	alert("asinh", "asinh(sinh(2)) = " + result); // approximately 2.0
}
```
