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
Angles between 90 and 91 degrees and between 270 and 271 degrees are treated as if the cosine were 0, and angles between 180 and 181 degrees as if the sine were 0. This makes right angles exact, but moves points rotated by an angle such as 90.5 degrees slightly.

To turn a point given on a map by a compass direction, where angles run clockwise, pass the negative angle.

## Example:
```NVGT
void main() {
	double quarter = 3.14159265358979 / 2;
	vector p = rotate(vector(3, 0, 5), vector(0, 0, 0), quarter);
	alert("Rotated", round(p.x, 2) + ", " + round(p.y, 2) + ", " + round(p.z, 2)); // 0, 3, 5
}
```
