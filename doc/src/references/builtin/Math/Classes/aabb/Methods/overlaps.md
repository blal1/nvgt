# overlaps
Check whether another box overlaps this one.

`bool aabb::overlaps(const aabb&in other) const;`

## Arguments:
* const aabb&in other: the box to check.

## Returns:
bool: true if the boxes overlap or touch each other.

## Remarks:
`test_collision()` does the same.

## Example:
```NVGT
void main() {
	aabb room(vector(0, 0, 0), vector(10, 10, 3)), light(vector(12, 5, 1), 3.0);
	alert("Light", room.overlaps(light) ? "It reaches into the room." : "It doesn't reach the room."); // It reaches into the room.
}
```
