# logb
Extracts the exponent of a floating-point number as a floating-point value.

```NVGT
float logb(float x);
double logb(double x);
```

## Arguments
* float/double x: the value whose exponent is to be extracted.

## Returns
float/double: the unbiased exponent of x as a floating-point number.

## Remarks
This function returns the exponent part of the floating-point representation as a floating-point number. For a normalized floating-point number x (not zero, subnormal, infinite, or NaN), the value of logb(x) is `floor(log2(|x|))`.

The returned value is the exponent such that 1 <= |x| * 2^(-logb(x)) < 2 for normalized numbers.

Special cases:
* logb(0) = -infinity
* logb(infinity) = infinity
* logb(NaN) = NaN

For the exponent as an integer, use `ilogb`.

## Example
```NVGT
void main() {
	double exp1 = logb(8.0);  // 3.0 (since 8 = 1.0 * 2^3)
	double exp2 = logb(0.5);  // -1.0 (since 0.5 = 1.0 * 2^-1)
	double exp3 = logb(1.0);  // 0.0 (since 1 = 1.0 * 2^0)
	alert("logb", "logb(8) = " + exp1 + "\nlogb(0.5) = " + exp2 + "\nlogb(1) = " + exp3);
}
```
