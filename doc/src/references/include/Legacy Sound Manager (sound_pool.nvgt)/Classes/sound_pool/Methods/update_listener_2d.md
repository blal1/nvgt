# update_listener_2d
Move or turn the listener in a world with 2 dimensions.

`void sound_pool::update_listener_2d(float listener_x, float listener_y, double rotation = 0.0);`

## Arguments:
* float listener_x, listener_y: the position of the listener.
* double rotation = 0.0: the direction the listener faces, in radians. Use `calculate_theta()` to convert from degrees.

## Remarks:
Call this from your game loop, or at least whenever the player moves or turns. If your game uses rotation, pass it on every call, because leaving it out makes the listener face north.
