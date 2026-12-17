# opEquals
Compares two body ids for equality.

`bool opEquals(const physics_body_id&in other) const;`

## Arguments:
* const physics_body_id&in other: the body id to compare with.

## Returns:
bool: true if both ids refer to the same body, false otherwise.

## Remarks:
Two body ids are equal when they have the same index and sequence number, meaning they identify exactly the same body. This is the operator behind `==`.

## Example:
```nvgt
void main() {
	physics_world world;
	physics_body_id ball1 = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(0, 0, 5), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_body_id ball2 = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(1, 0, 5), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_body_id ball1_copy = ball1;
	alert("Compare", "ball1 == ball1_copy: " + (ball1 == ball1_copy) + "\nball1 == ball2: " + (ball1 == ball2));
}
```
