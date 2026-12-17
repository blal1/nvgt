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

This function is fundamental in animation, graphics, physics simulations, and anywhere smooth transitions between values are needed.

The implementation guarantees that lerp(a, b, 0) == a and lerp(a, b, 1) == b exactly (not just approximately).

## Example
```NVGT
void main() {
	// Interpolate halfway between 10 and 20
	double mid = lerp(10.0, 20.0, 0.5);
	alert("lerp", "Midpoint: " + mid); // 15.0
	// Animate position over time
	double start_pos = 0.0;
	double end_pos = 100.0;
	for (double t = 0.0; t <= 1.0; t += 0.25) {
		double pos = lerp(start_pos, end_pos, t);
		// pos goes 0, 25, 50, 75, 100
	}
}
```
