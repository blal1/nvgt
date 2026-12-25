# update_listener_1d
Move the listener in a world with 1 dimension.

`void sound_pool::update_listener_1d(float listener_x);`

## Arguments:
* float listener_x: the position of the listener.

## Remarks:
Call this from your game loop, or at least whenever the player moves. It sets the other coordinates and the rotation of the listener to 0.

See `play_1d()` for an example.
