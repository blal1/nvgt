# reset_forced_key
Gives a key that was forced up or down back to the player.

`bool reset_forced_key(int key);`

## Arguments:
* int key: the key to reset, one of the values in the `key_code` enum.

## Returns:
bool: true on success, even if the key wasn't forced, false if the key code is invalid, no window has been shown or the change could not be reported.

## Remarks:
Use this function after `force_key_down()` or `force_key_up()`. The key returns to the state in which the player really holds it. If this is a change, it is reported as a press or release once events are processed. For example, `key_released()` returns true after you reset a key that was forced down and that nobody is holding.

To reset every key at once, see `reset_all_forced_keys()`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	force_key_down(KEY_A);
	wait(500);
	bool was_held = key_down(KEY_A);
	reset_forced_key(KEY_A);
	wait(5); // Process the release.
	alert("Result", "While forced: " + (was_held ? "held" : "up") + ". Afterwards: " + (key_down(KEY_A) ? "held" : "up") + ".");
}
```
