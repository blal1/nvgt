# conjugated
Get the conjugate of the quaternion.

`quaternion@ quaternion::conjugated() const;`

## Returns:
quaternion@: the conjugate, which for a rotation of length 1 is the opposite rotation.

## Example:
```NVGT
void main() {
	quaternion rotation = quaternion_from_axis_angle(vector(0, 0, 1), 0.5);
	vector v(3, 4, 0);
	vector turned = rotation * v;
	vector back = rotation.conjugated() * turned; // The opposite rotation.
	alert("Back again", round(back.x, 2) + ", " + round(back.y, 2)); // 3, 4
}
```
