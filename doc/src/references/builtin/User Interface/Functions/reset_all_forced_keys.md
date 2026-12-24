# reset_all_forced_keys
Gives all keys that were forced up or down back to the player.

`bool reset_all_forced_keys();`

## Returns:
bool: true on success, even if no key was forced, false if no window has been shown or a change could not be reported.

## Remarks:
This does the same as calling `reset_forced_key()` for each key on which you used `force_key_down()` or `force_key_up()`. Call it when a replay or demonstration ends, so that no key stays forced by mistake.

It doesn't affect keys that are held by the player or by `simulate_key_down()`. For those, see `reset_keyboard()`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	force_key_down(KEY_LEFT);
	force_key_down(KEY_LSHIFT);
	wait(5);
	string message = "Forced: " + keys_down().length() + " keys held. ";
	reset_all_forced_keys();
	wait(5);
	message += "After the reset: " + keys_down().length() + " keys held.";
	alert("Result", message);
}
```
