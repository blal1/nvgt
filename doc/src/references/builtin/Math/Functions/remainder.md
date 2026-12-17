# remainder
Computes the IEEE remainder of a division operation.

```NVGT
float remainder(float a, float b);
double remainder(double a, double b);
```

## Arguments
* float/double a: the dividend.
* float/double b: the divisor.

## Returns
float/double: the IEEE remainder of a/b.

## Remarks
The IEEE remainder is the value a - n*b, where n is the integer nearest to the exact value of a/b. When a/b is exactly halfway between two integers, n is the even one.

This differs from `fmod` which truncates toward zero instead of rounding to nearest.

The result can be negative even when both inputs are positive, if the nearest integer multiple of b is greater than a. The magnitude of the result is always at most |b|/2.

Special cases:
* remainder(x, y) = NaN if y is zero
* remainder(x, y) = NaN if x is infinite
* remainder(x, y) = x if y is infinite (and x is finite)
* remainder(NaN, y) = NaN
* remainder(x, NaN) = NaN

## Example
```NVGT
void main() {
	double r1 = remainder(5.3, 2.0);
	double r2 = fmod(5.3, 2.0);
	alert("Comparison", "remainder(5.3, 2.0) = " + r1 + "\nfmod(5.3, 2.0) = " + r2);
	// remainder gives -0.7 (nearest integer is 3)
	// fmod gives 1.3 (truncated quotient is 2)
}
```
