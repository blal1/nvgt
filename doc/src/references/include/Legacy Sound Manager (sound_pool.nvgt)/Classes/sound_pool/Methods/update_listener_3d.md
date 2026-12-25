# update_listener_3d
Move or turn the listener in a world with 3 dimensions.

1. `void sound_pool::update_listener_3d(float listener_x, float listener_y, float listener_z, double rotation = 0.0, bool refresh_y_is_elevation = true);`
2. `void sound_pool::update_listener_3d(vector listener, double rotation = 0.0, bool refresh_y_is_elevation = true);`

## Arguments:
* float listener_x, listener_y, listener_z: the position of the listener (1).
* vector listener: the position of the listener (2).
* double rotation = 0.0: the direction the listener faces, in radians. Use `calculate_theta()` to convert from degrees.
* bool refresh_y_is_elevation = true: whether to copy the global `sound_pool_default_y_elevation` property to the `y_is_elevation` property of the pool and of all its sounds.

## Remarks:
Call this from your game loop, or at least whenever the player moves or turns. See `play_3d()` for an example.

If you set `y_is_elevation` on the pool itself, pass false for the last argument. Otherwise this method overwrites it.
