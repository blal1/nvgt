# ilogb
Extracts the exponent of a floating-point number as an integer.

```NVGT
int ilogb(float x);
int ilogb(double x);
```

## Arguments
* float/double x: the value whose exponent is to be extracted.

## Returns
int: the unbiased exponent of x as a signed integer.

## Remarks
This function returns the exponent part of the floating-point representation. For a normalized floating-point number x (not zero, subnormal, infinite, or NaN), the value of ilogb(x) is the same as `floor(log2(|x|))`.

The returned value is the exponent such that 1 <= |x| * 2^(-ilogb(x)) < 2 for normalized numbers.

Special cases:
* ilogb(infinity) = 2147483647, the largest int
* ilogb(0) and ilogb(NaN) return an extreme value close to either end of the int range, which depends on the platform. On Windows these are -2147483648 and 2147483647.

For the exponent as a floating-point number, use `logb`.

## Example
```NVGT
void main() {
	int exp1 = ilogb(8.0);  // 3 (since 8 = 1.0 * 2^3)
	int exp2 = ilogb(0.5);  // -1 (since 0.5 = 1.0 * 2^-1)
	int exp3 = ilogb(1.0);  // 0 (since 1 = 1.0 * 2^0)
	alert("ilogb", "ilogb(8) = " + exp1 + "\nilogb(0.5) = " + exp2 + "\nilogb(1) = " + exp3);
}
```
