# scalbn
Multiplies a floating-point number by a power of the radix (usually 2).

```NVGT
float scalbn(float x, int exp);
float scalbn(float x, int64 exp);
double scalbn(double x, int exp);
double scalbn(double x, int64 exp);
```

## Arguments
* float/double x: the value to scale.
* int/int64 exp: the exponent (power of radix).

## Returns
float/double: x * radix^exp, where radix is typically 2.

## Remarks
On IEEE 754 systems (which includes all platforms NVGT supports), `scalbn` is equivalent to `ldexp` because the floating-point radix is 2.

The function efficiently computes x * 2^exp without computing 2^exp separately.

The int64 overload allows for very large exponents, though the result will be infinity or zero if the exponent causes overflow or underflow.

Special cases:
* scalbn(0, exp) = 0
* scalbn(infinity, exp) = infinity
* scalbn(NaN, exp) = NaN
* Overflow produces infinity with the appropriate sign
* Underflow produces zero or a subnormal number

## Example
```NVGT
void main() {
	double result = scalbn(1.0, 10);
	alert("scalbn", "1.0 * 2^10 = " + result); // 1024.0
}
```
