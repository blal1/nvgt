# rotate_axis_y
Find where the y axis ends up when rotated by the quaternion.

`vector@ quaternion::rotate_axis_y() const;`

## Returns:
vector@: the rotated y axis, which for a body is the direction it is facing.

## Example:
```NVGT
void main() {
	// Turn a quarter to the left, which is around the vertical axis.
	quaternion rotation = quaternion_from_axis_angle(vector(0, 0, 1), 1.5707964);
	vector forward = rotation.rotate_axis_y();
	alert("Forward", round(forward.x, 2) + ", " + round(forward.y, 2) + ", " + round(forward.z, 2)); // -1, 0, 0
}
```
