# exp
Returns e (Euler's number) raised to the given power.

```NVGT
float exp(float a);
double exp(double a);
```

## Arguments
* float/double a: the exponent value.

## Returns
float/double: e^a, where e is approximately 2.71828.

## Remarks
The exponential function is the inverse of the natural logarithm: if y = exp(x), then x = log(y).

This function is fundamental in mathematics, appearing in compound interest calculations, probability distributions, differential equations, and many other contexts.

Special cases:
* exp(0) = 1
* exp(1) = e (approximately 2.71828)
* exp(-infinity) = 0
* exp(infinity) = infinity
* exp(NaN) = NaN

For computing 2^x, use `exp2` instead for better accuracy. For computing e^x - 1, use `expm1` instead when x is close to zero.

## Example
```NVGT
void main() {
	double e = exp(1.0);
	alert("exp", "e = " + e); // approximately 2.71828
}
```
