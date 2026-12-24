# rint
Rounds a floating-point value to the nearest integer using the current rounding mode.

```NVGT
float rint(float x);
double rint(double x);
```

## Arguments
* float/double x: the value to round.

## Returns
float/double: the value rounded to the nearest integer according to the current rounding mode.

## Remarks
This function rounds to the nearest integer using the current floating-point rounding mode. On most systems, this is "round to nearest, ties to even" (banker's rounding).

In a script there is no difference between `rint` and `nearbyint`.

Special cases:
* rint(integer) = that integer
* rint(2.5) = 2 (ties to even)
* rint(3.5) = 4 (ties to even)
* rint(-2.5) = -2 (ties to even)
* rint(infinity) = infinity
* rint(NaN) = NaN

If you want 2.5 to become 3, use `round(x, 0)`, which rounds halves away from zero.

## Example
```NVGT
void main() {
	double a = rint(2.5); // 2.0 (round to even)
	double b = rint(3.5); // 4.0 (round to even)
	double c = rint(2.4); // 2.0
	double d = rint(2.6); // 3.0
	alert("rint", "rint(2.5) = " + a + "\nrint(3.5) = " + b + "\nrint(2.4) = " + c + "\nrint(2.6) = " + d);
}
```
