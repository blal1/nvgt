# atanh
Returns the inverse hyperbolic tangent (area hyperbolic tangent) of a value.

```NVGT
float atanh(float x);
double atanh(double x);
```

## Arguments
* float/double x: the value whose inverse hyperbolic tangent is to be calculated. Must be in the range (-1, 1).

## Returns
float/double: the inverse hyperbolic tangent of the value.

## Remarks
The inverse hyperbolic tangent is the inverse of the hyperbolic tangent function: if y = tanh(x), then x = atanh(y).

The domain of atanh is (-1, 1) because tanh(x) always produces values in this open interval.

Mathematically, atanh(x) = 0.5 * ln((1 + x) / (1 - x)).

Special cases:
* atanh(0) = 0
* atanh(1) = infinity
* atanh(-1) = -infinity
* atanh(x) = NaN if |x| > 1
* atanh(NaN) = NaN

## Example
```NVGT
void main() {
	double value = tanh(1.0); // tanh(1) is about 0.762
	double result = atanh(value);
	alert("atanh", "atanh(tanh(1)) = " + result); // approximately 1.0
}
```
