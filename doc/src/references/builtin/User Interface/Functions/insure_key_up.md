# insure_key_up
Makes NVGT consider a key released even though the user is still holding it.

`bool insure_key_up(int key);`

## Arguments:
* int key: the key to consider released, one of the values in the `key_code` enum.

## Returns:
bool: true if the key was physically held and is now considered released, false otherwise.

## Remarks:
Use this when you want to ignore a key that the user is still holding, for example when one part of your game gives way to another. After the call, `key_down()` returns false for this key until the user has let go of it and pressed it again, even though the operating system keeps repeating a held key. `keys_down()` leaves the key out as well, and `key_repeating()` ignores its repeats.

`key_released()` doesn't return true because of this function, but it still does when the user really lets go of the key.

A key that is held by `simulate_key_down()` is released as well, until it is pressed or simulated again.

This function does nothing for a key that is forced by `force_key_down()` or `force_key_up()`.

To release every key at once, see `reset_keyboard()`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Hold space, then press enter while you are still holding it.", true);
	while (!key_pressed(KEY_RETURN)) wait(5);
	insure_key_up(KEY_SPACE); // Stop detecting space until it is pressed again.
	screen_reader_output("Space is now ignored. Release it and press it again.", true);
	while (!key_down(KEY_SPACE)) wait(5);
	alert("Finished", "Space was detected again.");
}
```
