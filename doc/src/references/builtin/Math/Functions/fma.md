# fma
Computes a fused multiply-add operation: (a * b) + c with only one rounding.

```NVGT
float fma(float a, float b, float c);
double fma(double a, double b, double c);
```

## Arguments
* float/double a: the first multiplicand.
* float/double b: the second multiplicand.
* float/double c: the addend.

## Returns
float/double: (a * b) + c, computed as a single operation.

## Remarks
The fused multiply-add computes a*b + c as if with infinite precision, and only rounds once at the end. This provides better precision than computing a*b first, rounding, then adding c and rounding again.

Common uses include:
* Computing dot products with better precision
* Implementing higher-precision arithmetic
* Numerical integration methods
* Polynomial evaluation

Special cases involving infinities and NaNs follow IEEE 754 rules for the combined operation.

## Example
```NVGT
void main() {
	// 0.1 * 0.1 can't be stored exactly in a double, so the product is rounded.
	double x = 0.1;
	double product = x * x;
	double with_fma = fma(x, x, -product); // the exact product minus the rounded one, about -8.3e-19: this is the error that was made by rounding.
	double without_fma = x * x - product; // 0, the error is lost.
	alert("fma", "With fma: " + with_fma + "\nWithout fma: " + without_fma);
}
```
