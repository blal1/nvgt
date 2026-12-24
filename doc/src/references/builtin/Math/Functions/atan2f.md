# atan2f
Returns the arc tangent of y/x, using the signs of both arguments to determine the quadrant (single-precision version).

```NVGT
float atan2f(float y, float x);
```

## Arguments
* float y: the y-coordinate.
* float x: the x-coordinate.

## Returns
float: the arc tangent of y/x in radians, in the range [-PI, PI].

## Remarks
This is the single-precision (float) version of the two-argument arc tangent function. For double precision, use `atan2`.

Unlike `atanf(y / x)`, which also fails when x is 0, this function uses the signs of both arguments to determine the correct quadrant for the angle. This makes it suitable for converting Cartesian coordinates to polar angles.

The result represents the angle from the positive x-axis to the point (x, y), measured counter-clockwise.

## Example
```NVGT
void main() {
	// Angle to point (1, 1) from origin
	float angle = atan2f(1.0f, 1.0f);
	alert("atan2f", "Angle to (1,1): " + angle + " radians"); // approximately PI/4
}
```
