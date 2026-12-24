# cbrt
Returns the cube root of a value.

```NVGT
float cbrt(float a);
double cbrt(double a);
```

## Arguments
* float/double a: the value whose cube root is to be calculated.

## Returns
float/double: the cube root of the value.

## Remarks
Unlike the square root, the cube root is defined for all real numbers, including negative values. The cube root of a negative number is negative.

The cube root returns the number y such that y * y * y = a.

Special cases:
* cbrt(0) = 0
* cbrt(1) = 1
* cbrt(-1) = -1
* cbrt(8) = 2
* cbrt(-8) = -2
* cbrt(infinity) = infinity
* cbrt(-infinity) = -infinity
* cbrt(NaN) = NaN

## Example
```NVGT
void main() {
	double positive = cbrt(27.0);
	double negative = cbrt(-27.0);
	alert("cbrt", "cbrt(27) = " + positive + "\ncbrt(-27) = " + negative); // 3, -3
}
```
