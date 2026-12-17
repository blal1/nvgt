# opEquals
Compares two transforms for equality.

`bool opEquals(const physics_transform&in other) const;`

## Arguments:
* const physics_transform&in other: the transform to compare with.

## Returns:
bool: true if both transforms have identical position and rotation components, false otherwise.

## Remarks:
Two transforms are equal when all seven of their components match exactly: `px`, `py`, `pz`, `qx`, `qy`, `qz`, and `qw`. This is the operator behind `==`.

## Example:
```nvgt
void main() {
	physics_transform t1(vector(1, 2, 3), IDENTITY_QUATERNION);
	physics_transform t2(vector(1, 2, 3), IDENTITY_QUATERNION);
	physics_transform t3(vector(4, 5, 6), IDENTITY_QUATERNION);
	alert("Compare", "t1 == t2: " + (t1 == t2) + "\nt1 == t3: " + (t1 == t3));
}
```
