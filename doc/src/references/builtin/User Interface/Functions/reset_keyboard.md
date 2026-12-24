# reset_keyboard
Releases every key that is held, as far as NVGT is concerned.

`void reset_keyboard();`

## Remarks:
For every key that is down, including those held by `simulate_key_down()`, this generates a release just as if the user had let go of it. This means that `key_released()` and `on_key_release` report these keys the next time events are processed, which happens in `wait()` or `refresh_window()`. Use it when one part of your game gives way to another, so that keys held during the change have no effect on the new part.

This function is called automatically when your window loses focus, for example because a dialog appears or the user switches to another program.

Keys forced by `force_key_down()` are not affected, use `reset_all_forced_keys()` for them. It doesn't change the text waiting to be returned by `get_characters()`. To release a single key, see `insure_key_up()`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Hold any keys, then press enter.", true);
	while (!key_pressed(KEY_RETURN)) wait(5);
	string message = "Before: " + keys_down().length() + " keys held. ";
	reset_keyboard();
	wait(5); // Process the releases.
	message += "After: " + keys_down().length() + " keys held.";
	alert("Result", message);
}
```
