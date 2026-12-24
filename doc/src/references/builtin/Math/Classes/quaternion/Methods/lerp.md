# lerp
Interpolate between this rotation and another in a straight line.

`quaternion@ quaternion::lerp(const quaternion&in dest, float t) const;`

## Arguments:
* const quaternion&in dest: the rotation to move towards.
* float t: how far to move, from 0 for this rotation to 1 for dest.

## Returns:
quaternion@: the rotation in between.

## Remarks:
The components are blended without any correction, so the length of the result is less than 1. Call `normalized()` on it before using it as a rotation. The speed of the rotation is not constant either, and the longer way around may be taken. Use `slerp()` unless the two rotations are close to each other.
