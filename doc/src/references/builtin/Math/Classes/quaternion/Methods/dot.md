# dot
Calculate the dot product of this quaternion and another.

`float quaternion::dot(const quaternion&in other) const;`

## Arguments:
* const quaternion&in other: the other quaternion.

## Returns:
float: the dot product. For two normalized quaternions, its absolute value is 1 if they are the same rotation, and closer to 0 the more different they are.

## Remarks:
A quaternion whose four components are negated is the same rotation as the original, so the dot product of equal rotations can also be -1.
