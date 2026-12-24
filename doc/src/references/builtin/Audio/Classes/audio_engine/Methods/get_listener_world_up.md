# get_listener_world_up
Get which way is up for a listener.

`vector@ audio_engine::get_listener_world_up(int index) const;`

## Arguments:
* int index: the number of the listener, starting at 0. An engine has only one listener, so this is always 0.

## Returns:
vector@: the up direction.
