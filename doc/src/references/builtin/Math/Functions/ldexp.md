# ldexp
Multiplies a floating-point number by a power of 2.

```NVGT
float ldexp(float x, int exp);
double ldexp(double x, int exp);
```

## Arguments
* float/double x: the value to scale.
* int exp: the exponent (power of 2).

## Returns
float/double: x * 2^exp.

## Remarks
This function efficiently computes x * 2^exp without computing 2^exp separately. It is the inverse of `frexp`.

This is useful for scaling values by powers of 2, reconstructing floating-point numbers from their components, and implementing numerical algorithms that need to adjust exponents.

Special cases:
* ldexp(0, exp) = 0
* ldexp(infinity, exp) = infinity
* ldexp(NaN, exp) = NaN
* Overflow produces infinity with the appropriate sign
* Underflow produces zero or a subnormal number

## Example
```NVGT
void main() {
	// Compute 1.5 * 2^3 = 1.5 * 8 = 12
	double result = ldexp(1.5, 3);
	alert("ldexp", "1.5 * 2^3 = " + result); // 12.0
	// Quick doubling and halving
	double val = 100.0;
	alert("Powers of 2", "100 * 4 = " + ldexp(val, 2) + "\n100 / 8 = " + ldexp(val, -3));
}
```
