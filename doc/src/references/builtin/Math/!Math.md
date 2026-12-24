# Math
This section contains the mathematical functions, the constants that describe floating point numbers, and the classes for vectors, rotations and other geometry.

## Finding the right function
* To round a number, see `round()`, `floor()`, `ceil()` and `trunc()`.
* To keep a number inside a range, see `clamp()`. To blend between two numbers, see `lerp()`.
* To work with angles, see `sin()`, `cos()` and `atan2()`.
* To work with distances and directions in two or three dimensions, see `hypot()` and the `vector` class.
* To compare numbers that were calculated in different ways, see `close_to()`.
* To calculate an expression typed by the user, see `tinyexpr()`.
* Random numbers have their own section, called Pseudorandom Generation.

## Angles
All functions that take or return an angle use radians. Half a turn is 180 degrees or about 3.14159265 radians, so multiply degrees by `3.14159265 / 180` to get radians and multiply radians by `180 / 3.14159265` to get degrees. There is no predefined constant for pi, so declare one if you need it often, for example `const double PI = 3.14159265358979;`.

The trigonometric functions measure angles counterclockwise, starting at the direction of the positive x axis (east). Game maps usually use a compass heading instead, which is measured clockwise starting at north. For a heading in radians, a step forward changes x by `sin(heading)` and y by `cos(heading)`. The rotation.nvgt include has functions that do this for you and that use degrees.

## float and double versions
Most functions exist for both types. In some cases the two versions share a name, as with `log2()`. In others the double version has the plain name and the float version ends with an f, as with `sin()` and `sinf()`. Unless you have a reason to do otherwise, use double.

When the two versions share a name, a plain integer doesn't tell the compiler which one you want, and `log2(8)` fails to compile with the message "Multiple matching signatures". Write `log2(8.0)`, or pass a variable of type float or double.

## Invalid results
A calculation that has no answer in ordinary numbers gives one of two special values: infinity, for example `log(0)` or a result that is too large, or NaN (not a number), for example `sqrt(-1)`. No error is reported, and calculations that use such a value usually give another one. Use `is_finite()` to check a result that could be invalid.

Dividing by zero is different. In a script, the `/` and `%` operators throw a "Divide by zero" exception, for floating point numbers as well as for integers. Check the divisor before dividing.

## For users of BGT
Several functions have shorter names in NVGT: absolute is `abs()`, arc_cosine is `acos()`, arc_sine is `asin()`, arc_tangent is `atan()`, ceiling is `ceil()`, cosine is `cos()`, exponent is `exp()`, power is `pow()`, sine is `sin()`, square_root is `sqrt()` and tangent is `tan()`. The bgt_compat.nvgt include defines the old names, except for exponent.

Where BGT returned 0 for a value that a function can't handle or for a result that is too large, NVGT returns NaN or infinity as described above. A check such as `if (log(x) == 0)` therefore doesn't detect errors anymore.

## Example
```NVGT
const double PI = 3.14159265358979;

double calculate_angle(double x, double y, double target_x, double target_y) {
	// Swapping x and y turns the mathematical angle into a compass heading, 0 being north and 90 being east.
	double degrees = atan2(target_x - x, target_y - y) * 180 / PI;
	return degrees < 0 ? degrees + 360 : degrees;
}

void main() {
	// The player is at 10, 10 and hears something at 13, 14.
	double distance = hypot(13.0 - 10.0, 14.0 - 10.0);
	double heading = calculate_angle(10, 10, 13, 14);
	alert("Target", round(distance, 1) + " steps away, at " + round(heading, 0) + " degrees"); // 5 steps away, at 37 degrees
}
```
