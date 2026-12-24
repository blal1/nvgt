# lerp
Performs linear interpolation between two values.

```NVGT
float lerp(float a, float b, float t);
double lerp(double a, double b, double t);
```

## Arguments
* float/double a: the starting value (returned when t = 0).
* float/double b: the ending value (returned when t = 1).
* float/double t: the interpolation factor, typically in the range [0, 1].

## Returns
float/double: the linearly interpolated value a + t*(b - a).

## Remarks
Linear interpolation (lerp) computes a value between a and b based on the interpolation factor t. When t = 0, the result is exactly a. When t = 1, the result is exactly b. Values of t between 0 and 1 produce proportionally intermediate results.

Values of t outside [0, 1] produce extrapolated results: t < 0 extrapolates before a, and t > 1 extrapolates past b.

This is the usual way to move something smoothly from one value to another, such as a fading volume, the pitch of an engine that speeds up, or the position of a moving object.

## Example
```NVGT
void main() {
	// Interpolate halfway between 10 and 20
	double mid = lerp(10.0, 20.0, 0.5);
	alert("lerp", "Midpoint: " + mid); // 15.0
	// The positions of an object that moves from 0 to 100 in four steps.
	string positions;
	for (int step = 0; step <= 4; step++) positions += lerp(0.0, 100.0, step / 4.0) + " ";
	alert("Moving", positions); // 0 25 50 75 100
}
```
