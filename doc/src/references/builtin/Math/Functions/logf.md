# logf
Returns the natural logarithm (base e) of a value (single-precision version).

```NVGT
float logf(float a);
```

## Arguments
* float a: the value whose natural logarithm is to be calculated. Must be positive.

## Returns
float: the natural logarithm of the value.

## Remarks
This is the single-precision (float) version of the natural logarithm function. For double precision, use `log`.

The natural logarithm is the inverse of the exponential function: if y = exp(x), then x = log(y).

Special cases:
* logf(1) = 0
* logf(e) = 1
* logf(0) = -infinity
* logf(x) = NaN if x < 0
* logf(infinity) = infinity
* logf(NaN) = NaN

For base-10 logarithm, use `log10`. For base-2 logarithm, use `log2`.

## Example
```NVGT
void main() {
	float value = 2.71828f;
	alert("logf", "ln(e) = " + logf(value)); // approximately 1.0
}
```
