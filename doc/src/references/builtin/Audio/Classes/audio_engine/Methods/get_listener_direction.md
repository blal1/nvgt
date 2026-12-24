# get_listener_direction
Get the direction a listener faces.

`vector@ audio_engine::get_listener_direction(int index) const;`

## Arguments:
* int index: the number of the listener, starting at 0. An engine has only one listener, so this is always 0.

## Returns:
vector@: the direction.
