# force_key_down
Keeps a key held down, as far as NVGT is concerned, until you reset it.

`bool force_key_down(int key);`

## Arguments:
* int key: the key to hold, one of the values in the `key_code` enum.

## Returns:
bool: true on success, false if the key code is invalid, no window has been shown or the press could not be reported.

## Remarks:
From this call on, `key_down()` returns true for the key and `keys_down()` contains it, whatever the player does with the real key. If the key wasn't held before, `key_pressed()` and the `on_key_press` event report a press once events are processed, which happens in `wait()` or `refresh_window()`.

Call `reset_forced_key()` or `reset_all_forced_keys()` to give the key back to the player, or `force_key_up()` to force it into the other state. Until then, `simulate_key_down()`, `simulate_key_up()` and `insure_key_up()` fail for this key, and `reset_keyboard()` and the loss of the window's focus don't change it.

This is useful to replay recorded input or to show the player how something is done, without letting the keyboard interfere. If the player should be able to take over at any time, use `simulate_key_down()` instead.

Only your own program sees the key. While a shift, control, alt or Windows/command key is forced, the real key can still change `keyboard_modifiers`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	force_key_down(KEY_SPACE);
	screen_reader_output("Space is forced down. Press and release it as often as you like, then press enter.", true);
	bool always_down = true;
	while (!key_pressed(KEY_RETURN)) {
		wait(5);
		if (!key_down(KEY_SPACE)) always_down = false;
	}
	reset_forced_key(KEY_SPACE);
	alert("Result", always_down ? "Space was down all the time." : "Space was released.");
}
```
