# hypot
Computes the length of the hypotenuse of a right triangle, or the Euclidean distance from the origin.

```NVGT
float hypot(float a, float b);
float hypot(float a, float b, float c);
double hypot(double a, double b);
double hypot(double a, double b, double c);
```

## Arguments
* float/double a: the first value (or x-coordinate).
* float/double b: the second value (or y-coordinate).
* float/double c: the third value (or z-coordinate) for the 3D version.

## Returns
float/double: sqrt(a^2 + b^2) for the 2D version, or sqrt(a^2 + b^2 + c^2) for the 3D version.

## Remarks
This function computes the Euclidean distance more accurately than writing `sqrt(a*a + b*b)` directly, avoiding overflow and underflow for very large or very small values.

The 2D version computes the length of the hypotenuse of a right triangle with legs a and b, or equivalently, the distance from the origin to point (a, b).

The 3D version computes the distance from the origin to point (a, b, c) in three-dimensional space.

Special cases:
* hypot(x, 0) = |x|
* hypot(infinity, any) = infinity (even if the other argument is NaN)
* hypot(NaN, non-infinity) = NaN

## Example
```NVGT
void main() {
	// 3-4-5 right triangle
	double h = hypot(3.0, 4.0);
	alert("hypot", "Hypotenuse of 3-4 triangle: " + h); // 5.0
	// 3D distance
	double d = hypot(1.0, 2.0, 2.0);
	alert("hypot3D", "Distance to (1,2,2): " + d); // 3.0
}
```
