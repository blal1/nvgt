# destroy_body
Free a body, removing it from the world if it is still in it.

`void physics_world::destroy_body(const physics_body_id&in id);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.

## Remarks:
The id can't be used again afterwards. Any user data attached to the body is released. Nothing happens if the body doesn't exist.

The body of a physics_character is not destroyed by this, but when the last handle to the character is released.
