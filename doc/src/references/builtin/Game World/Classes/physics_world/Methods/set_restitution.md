# set_restitution
Set how bouncy a body is.

`void physics_world::set_restitution(const physics_body_id&in id, float v);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* float v: the restitution, where 0 means a body stops dead when it hits something and 1 means it bounces back with all the speed it came with.

## Remarks:
When two bodies touch, the higher of their values is used, so a rubber ball bounces on any floor. A body whose shape has no material starts with 0.
