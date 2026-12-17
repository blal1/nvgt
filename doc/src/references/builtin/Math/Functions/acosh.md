# acosh
Returns the inverse hyperbolic cosine (area hyperbolic cosine) of a value.

```NVGT
float acosh(float x);
double acosh(double x);
```

## Arguments
* float/double x: the value whose inverse hyperbolic cosine is to be calculated. Must be >= 1.

## Returns
float/double: the inverse hyperbolic cosine of the value.

## Remarks
The inverse hyperbolic cosine is the inverse of the hyperbolic cosine function: if y = cosh(x) for x >= 0, then x = acosh(y).

The domain of acosh is [1, infinity) because cosh(x) is always >= 1.

Mathematically, acosh(x) = ln(x + sqrt(x^2 - 1)).

Special cases:
* acosh(1) = 0
* acosh(x) = NaN if x < 1
* acosh(infinity) = infinity
* acosh(NaN) = NaN

## Example
```NVGT
void main() {
	double value = cosh(2.0); // cosh(2) is about 3.762
	double result = acosh(value);
	alert("acosh", "acosh(cosh(2)) = " + result); // approximately 2.0
}
```
