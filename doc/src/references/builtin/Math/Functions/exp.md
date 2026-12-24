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

A negative argument gives a curve that starts at 1 and falls towards 0, quickly at first and then ever more slowly. This is a good model for things that fade out, such as an echo.

Special cases:
* exp(0) = 1
* exp(1) = e (approximately 2.71828)
* exp(-infinity) = 0
* exp(infinity) = infinity
* exp(NaN) = NaN
* If the result is too large to be represented, it is infinity. For a double this happens from about 709.8, for a float from about 88.7.

For computing 2^x, use `exp2` instead. For computing e^x - 1, use `expm1` instead when x is close to zero.

## Example
```NVGT
void main() {
	double e = exp(1.0);
	alert("exp", "e = " + e); // approximately 2.71828
}
```
