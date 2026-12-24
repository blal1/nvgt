# get_listener_velocity
Get how fast a listener is moving.

`vector@ audio_engine::get_listener_velocity(int index) const;`

## Arguments:
* int index: the number of the listener, starting at 0. An engine has only one listener, so this is always 0.

## Returns:
vector@: the velocity.
