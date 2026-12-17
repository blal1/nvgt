# nearbyint
Rounds a floating-point value to the nearest integer using the current rounding mode.

```NVGT
float nearbyint(float x);
double nearbyint(double x);
```

## Arguments
* float/double x: the value to round.

## Returns
float/double: the value rounded to the nearest integer according to the current rounding mode.

## Remarks
This function rounds to the nearest integer using the current floating-point rounding mode. On most systems, this is "round to nearest, ties to even" (banker's rounding).

The difference between `nearbyint` and `rint` is that `nearbyint` never raises the "inexact" floating-point exception, while `rint` does when the result differs from the input.

Special cases:
* nearbyint(integer) = that integer
* nearbyint(2.5) = 2 (ties to even)
* nearbyint(3.5) = 4 (ties to even)
* nearbyint(-2.5) = -2 (ties to even)
* nearbyint(infinity) = infinity
* nearbyint(NaN) = NaN

## Example
```NVGT
void main() {
	double a = nearbyint(2.5); // 2.0 (round to even)
	double b = nearbyint(3.5); // 4.0 (round to even)
	double c = nearbyint(2.4); // 2.0
	double d = nearbyint(2.6); // 3.0
	alert("nearbyint", "nearbyint(2.5) = " + a + "\nnearbyint(3.5) = " + b);
}
```
