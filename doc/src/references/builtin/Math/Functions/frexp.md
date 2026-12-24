# frexp
Decomposes a floating-point number into a normalized fraction and a power of 2.

```NVGT
float frexp(float x, int&out exp);
double frexp(double x, int&out exp);
```

## Arguments
* float/double x: the value to decompose.
* int&out exp: receives the exponent as an integer.

## Returns
float/double: the normalized fraction, whose absolute value is in the range [0.5, 1), or zero.

## Remarks
This function breaks down a floating-point number x into a mantissa m and an exponent e such that x = m * 2^e, where the absolute value of m is in the range [0.5, 1) (or zero if x is zero).

For negative values, the fraction is negative as well. This is useful for examining the internal representation of floating-point numbers or normalizing values.

The inverse operation is `ldexp(m, e)`, which computes m * 2^e.

Special cases:
* frexp(0, exp) returns 0 and sets exp to 0
* frexp(infinity, exp) returns infinity
* frexp(NaN, exp) returns NaN

## Example
```NVGT
void main() {
	int exponent;
	double fraction = frexp(8.0, exponent);
	// 8.0 = 0.5 * 2^4
	alert("frexp", "8.0 = " + fraction + " * 2^" + exponent); // 0.5 * 2^4
	// Reconstruct the original value
	double original = ldexp(fraction, exponent);
	alert("ldexp", "Reconstructed: " + original); // 8.0
}
```
