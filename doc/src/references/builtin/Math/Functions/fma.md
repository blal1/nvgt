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

This operation is fundamental in many numerical algorithms and is often hardware-accelerated on modern processors.

Common uses include:
* Computing dot products with better precision
* Implementing higher-precision arithmetic
* Numerical integration methods
* Polynomial evaluation

Special cases involving infinities and NaNs follow IEEE 754 rules for the combined operation.

## Example
```NVGT
void main() {
	// Computing 1e30 * 1e30 - 1e60 without fma loses precision
	double a = 1e30;
	double b = 1e30;
	double c = -1e60;
	double with_fma = fma(a, b, c);
	double without_fma = a * b + c;
	alert("fma", "With fma: " + with_fma + "\nWithout fma: " + without_fma);
}
```
