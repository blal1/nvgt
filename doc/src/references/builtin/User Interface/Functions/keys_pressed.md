# keys_pressed
Get a list of all the keys that were just pressed.

`int[]@ keys_pressed();`

## Returns:
int[]@: the codes of the keys that were just pressed, or an empty array if there are none. They are values of the `key_code` enum.

## Remarks:
This function is useful when any key is acceptable, for example to let the user choose a key for an action, or for "press any key to continue".

It shares its state with `key_pressed()`. By default, every press it returns is used up, so a later call to `key_pressed()` for the same key returns false. Check the keys that matter to you, such as escape, in the array you received. See `legacy_input_mode` for a way to avoid this.

The keys are in order of their codes, not in the order they were pressed. Modifier keys such as shift are included.

## Example:
```NVGT
// Lets the user choose the key for an action, and returns its code.
int choose_key(const string&in action) {
	keys_pressed(); // Forget anything that was pressed earlier.
	screen_reader_output("Press the key you want to use to " + action + ".", true);
	while (true) {
		wait(5);
		int[]@ pressed = keys_pressed();
		if (pressed.length() > 0) return pressed[0];
	}
	return KEY_UNKNOWN;
}
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	int jump_key = choose_key("jump");
	screen_reader_output(get_key_name(jump_key) + " it is. Press it to jump, or escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(jump_key)) screen_reader_output("Jump!", true);
	}
}
```
