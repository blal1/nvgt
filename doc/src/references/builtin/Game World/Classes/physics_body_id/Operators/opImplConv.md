# opImplConv
Converts a body id to a string.

`string opImplConv() const;`

## Returns:
string: a string representation of the body id, such as `"jolt_body_id(0:1)"` for index 0 and sequence number 1, or `"jolt_body_id(invalid)"` if the id is invalid.

## Remarks:
This implicit conversion allows you to concatenate a body id directly with strings or pass it to functions that expect a string. The format shows the index and sequence number separated by a colon.

## Example:
```nvgt
void main() {
	physics_world world;
	physics_body_id ball = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(0, 0, 5), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_body_id invalid_id;
	alert("Body IDs", "Ball: " + ball + "\nInvalid: " + invalid_id);
}
```
