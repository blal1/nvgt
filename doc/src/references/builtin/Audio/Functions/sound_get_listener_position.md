# sound_get_listener_position
Get the position of a listener of the default engine.

`vector@ sound_get_listener_position(uint listener_index = 0);`

## Arguments:
* uint listener_index = 0: the listener to get the position of.

## Returns:
vector@: the position of the listener.

## Remarks:
This is the same as `sound_default_engine.get_listener_position()`.

## Example:
```NVGT
void main() {
	sound_set_listener_position(3, 4, 0);
	vector position = sound_get_listener_position();
	alert("The listener is at", position.x + ", " + position.y + ", " + position.z); // 3, 4, 0
}
```
