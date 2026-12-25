# get_key_name
Converts a key code to the name of the key.

`string get_key_name(int key);`

## Arguments:
* int key: the key code to look up, one of the values in the `key_code` enum.

## Returns:
string: the name of the key, or an empty string if the code is invalid or the key has no name.

## Remarks:
The names are in English, such as "A", "Space" or "Left Shift". Use `set_key_name()` to change them, for example to translate them.

The name describes the position of the key on a US keyboard, not what the user's keyboard types. On a French AZERTY keyboard, the key that types an a is called "Q". See `get_key_character()` for what it types.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Press any key to hear its name, or escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int[]@ pressed = keys_pressed();
		if (pressed.find(KEY_ESCAPE) >= 0) return; // keys_pressed has used up the press, so key_pressed wouldn't see it.
		for (uint i = 0; i < pressed.length(); i++)
			screen_reader_output(get_key_name(pressed[i]), true);
	}
}
```
