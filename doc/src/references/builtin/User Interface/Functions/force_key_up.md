# force_key_up
Keeps a key released, as far as NVGT is concerned, until you reset it.

`bool force_key_up(int key);`

## Arguments:
* int key: the key to release, one of the values in the `key_code` enum.

## Returns:
bool: true on success, false if the key code is invalid, no window has been shown or the release could not be reported.

## Remarks:
From this call on, `key_down()` returns false for the key, and pressing it has no effect in your program: `key_pressed()`, `key_repeating()` and the events for keys ignore it as well. If the key was held before, `key_released()` and the `on_key_release` event report a release once events are processed, which happens in `wait()` or `refresh_window()`.

After `force_key_down()`, this function doesn't return the control of the key to the player. It only changes the state in which the key is forced. To let the player use the key again, call `reset_forced_key()` or `reset_all_forced_keys()`.

If you want to ignore a key only until the player lets go of it, use `insure_key_up()` instead.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	force_key_up(KEY_SPACE);
	screen_reader_output("Space is disabled for 5 seconds. Try to press it.", true);
	timer t;
	while (t.elapsed < 5000) {
		wait(5);
		if (key_pressed(KEY_SPACE)) screen_reader_output("This is never spoken.", true);
	}
	reset_forced_key(KEY_SPACE);
	screen_reader_output("Now press space again.", true);
	while (!key_pressed(KEY_SPACE)) wait(5);
	alert("Finished", "Space works again.");
}
```
