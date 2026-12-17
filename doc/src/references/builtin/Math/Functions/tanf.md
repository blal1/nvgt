# tanf
Returns the tangent of an angle given in radians (single-precision version).

```NVGT
float tanf(float x);
```

## Arguments
* float x: the angle in radians.

## Returns
float: the tangent of the angle.

## Remarks
This is the single-precision (float) version of the tangent function. For double precision, use `tan`.

The tangent function is periodic with period PI. It has vertical asymptotes at odd multiples of PI/2. Special cases:
* tanf(0) = 0
* tanf(PI/4) = 1
* tanf(NaN) = NaN
* tanf(infinity) = NaN

## Example
```NVGT
void main() {
	float angle = 3.14159265f / 4.0f; // PI/4
	alert("tanf", "tan(PI/4) = " + tanf(angle)); // approximately 1.0
}
```
