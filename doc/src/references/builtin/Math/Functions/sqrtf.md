# sqrtf
Returns the square root of a value (single-precision version).

```NVGT
float sqrtf(float a);
```

## Arguments
* float a: the value whose square root is to be calculated. Must be non-negative.

## Returns
float: the square root of the value.

## Remarks
This is the single-precision (float) version of the square root function. For double precision, use `sqrt`.

The square root function returns the non-negative number y such that y * y = a.

Special cases:
* sqrtf(0) = 0
* sqrtf(1) = 1
* sqrtf(4) = 2
* sqrtf(x) = NaN if x < 0
* sqrtf(infinity) = infinity
* sqrtf(NaN) = NaN

For cube roots, use `cbrt`.

## Example
```NVGT
void main() {
	float value = 16.0f;
	alert("sqrtf", "sqrt(16) = " + sqrtf(value)); // 4.0
}
```
