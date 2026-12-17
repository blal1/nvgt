# sinf
Returns the sine of an angle given in radians (single-precision version).

```NVGT
float sinf(float x);
```

## Arguments
* float x: the angle in radians.

## Returns
float: the sine of the angle, in the range [-1, 1].

## Remarks
This is the single-precision (float) version of the sine function. For double precision, use `sin`.

The sine function is periodic with period 2*PI. Special cases:
* sinf(0) = 0
* sinf(PI/2) = 1
* sinf(PI) = 0 (approximately, due to floating-point precision)
* sinf(NaN) = NaN
* sinf(infinity) = NaN

## Example
```NVGT
void main() {
	float angle = 3.14159265f / 2.0f; // PI/2
	alert("sinf", "sin(PI/2) = " + sinf(angle)); // approximately 1.0
}
```
