# rotate
Rotate a point around another on the x y plane.

`vector@ rotate(const vector&in point, const vector&in origin, double theta, bool maintain_z = true);`

## Arguments:
* const vector&in point: the point to rotate.
* const vector&in origin: the point to rotate around.
* double theta: the angle to rotate by in radians, counterclockwise.
* bool maintain_z = true: whether to keep the point's z coordinate. If false, the result's z is 0.

## Returns:
vector@: the rotated point.

## Remarks:
Angles within a thousandth of a degree of 90, 180 and 270 degrees are treated as exactly that angle, so that right angles give exact results in spite of rounding.

To turn a point given on a map by a compass direction, where angles run clockwise, pass the negative angle.

## Example:
```NVGT
void main() {
	double quarter = 3.14159265358979 / 2;
	vector p = rotate(vector(3, 0, 5), vector(0, 0, 0), quarter);
	alert("Rotated", round(p.x, 2) + ", " + round(p.y, 2) + ", " + round(p.z, 2)); // 0, 3, 5
}
```
