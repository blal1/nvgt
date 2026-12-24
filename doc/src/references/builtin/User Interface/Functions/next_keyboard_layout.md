# next_keyboard_layout
Switch to the next keyboard layout on the system.

`void next_keyboard_layout();`

## Remarks:
This function switches to the next keyboard input layout on Windows. It is equivalent to pressing the keyboard layout switching key combination.

On non-Windows platforms, this function does nothing.

The layout affects the text returned by `get_characters()`. It doesn't affect functions such as `key_pressed()`, because key codes describe the position of a key.

## Example:
```NVGT
void main() {
	show_window("Press F2 to switch the layout, or type something. Escape quits");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_F2)) next_keyboard_layout();
		string typed = get_characters();
		if (!typed.empty()) screen_reader_speak(typed);
	}
}
```
