# atanf
Returns the arc tangent (inverse tangent) of a value (single-precision version).

```NVGT
float atanf(float x);
```

## Arguments
* float x: the value whose arc tangent is to be calculated.

## Returns
float: the arc tangent of the value in radians, in the range [-PI/2, PI/2].

## Remarks
This is the single-precision (float) version of the arc tangent function. For double precision, use `atan`.

The arc tangent is the inverse of the tangent function: if y = tan(x), then x = atan(y).

Special cases:
* atanf(0) = 0
* atanf(1) = PI/4
* atanf(infinity) = PI/2
* atanf(-infinity) = -PI/2
* atanf(NaN) = NaN

## Example
```NVGT
void main() {
	float value = 1.0f;
	alert("atanf", "atan(1) = " + atanf(value) + " radians"); // approximately PI/4
}
```
