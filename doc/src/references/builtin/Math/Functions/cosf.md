# cosf
Returns the cosine of an angle given in radians (single-precision version).

```NVGT
float cosf(float x);
```

## Arguments
* float x: the angle in radians.

## Returns
float: the cosine of the angle, in the range [-1, 1].

## Remarks
This is the single-precision (float) version of the cosine function. For double precision, use `cos`.

The cosine function is periodic with period 2*PI. Special cases:
* cosf(0) = 1
* cosf(PI/2) = 0 (approximately, due to floating-point precision)
* cosf(PI) = -1
* cosf(NaN) = NaN
* cosf(infinity) = NaN

## Example
```NVGT
void main() {
	float angle = 0.0f;
	alert("cosf", "cos(0) = " + cosf(angle)); // 1.0
}
```
