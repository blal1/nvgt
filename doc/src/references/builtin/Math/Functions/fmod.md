# fmod
Computes the floating-point remainder of a division operation.

```NVGT
float fmod(float a, float b);
double fmod(double a, double b);
```

## Arguments
* float/double a: the dividend.
* float/double b: the divisor.

## Returns
float/double: the floating-point remainder of a/b.

## Remarks
The result has the same sign as the dividend (a) and has a magnitude less than |b|.

Mathematically, fmod(a, b) = a - trunc(a/b) * b, where trunc rounds toward zero.

This differs from the `remainder` function, which rounds to the nearest integer instead of truncating.

In a script the `%` operator does the same thing with floating-point values, except that it throws a "Divide by zero" exception if b is zero.

Special cases:
* fmod(x, y) = NaN if y is zero
* fmod(x, y) = NaN if x is infinite
* fmod(x, y) = x if y is infinite (and x is finite)
* fmod(NaN, y) = NaN
* fmod(x, NaN) = NaN

## Example
```NVGT
void main() {
	double result = fmod(5.3, 2.0);
	alert("fmod", "fmod(5.3, 2.0) = " + result); // 1.3
	// Negative dividend
	result = fmod(-5.3, 2.0);
	alert("fmod negative", "fmod(-5.3, 2.0) = " + result); // -1.3
}
```
