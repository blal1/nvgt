# overlaps
Check whether another box overlaps this one.

`bool aabb::overlaps(const aabb&in other) const;`

## Arguments:
* const aabb&in other: the box to check.

## Returns:
bool: true if the boxes overlap or touch each other.

## Remarks:
`test_collision()` does the same.
