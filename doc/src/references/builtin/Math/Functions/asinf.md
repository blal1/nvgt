# asinf
Returns the arc sine (inverse sine) of a value (single-precision version).

```NVGT
float asinf(float x);
```

## Arguments
* float x: the value whose arc sine is to be calculated. Must be in the range [-1, 1].

## Returns
float: the arc sine of the value in radians, in the range [-PI/2, PI/2].

## Remarks
This is the single-precision (float) version of the arc sine function. For double precision, use `asin`.

The arc sine is the inverse of the sine function: if y = sin(x), then x = asin(y).

Special cases:
* asinf(0) = 0
* asinf(1) = PI/2
* asinf(-1) = -PI/2
* asinf(x) = NaN if |x| > 1

## Example
```NVGT
void main() {
	float value = 1.0f;
	alert("asinf", "asin(1) = " + asinf(value) + " radians"); // approximately PI/2
}
```
