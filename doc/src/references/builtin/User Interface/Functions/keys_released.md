# keys_released
Get a list of all the keys that were just released.

`int[]@ keys_released();`

## Returns:
int[]@: the codes of the keys that were just released, or an empty array if there are none. They are values of the `key_code` enum.

## Remarks:
This function shares its state with `key_released()`. By default, every release it returns is used up, so a later call to either function doesn't report it again. See `legacy_input_mode` for a way to avoid this.

By default, a release that nobody has read is remembered until the key is pressed again. To only find out about releases from now on, call this function once and ignore the result.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Press and release some keys, or press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int[]@ released = keys_released();
		for (uint i = 0; i < released.length(); i++)
			screen_reader_output(get_key_name(released[i]) + " released", false);
	}
}
```
