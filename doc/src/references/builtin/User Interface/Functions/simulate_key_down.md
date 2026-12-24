# simulate_key_down
Makes NVGT behave as if the user had pressed a key.

`bool simulate_key_down(int key);`

## Arguments:
* int key: the key to press, one of the values in the `key_code` enum.

## Returns:
bool: true if the key press was added to the events waiting to be processed, false if the key code is invalid, no window has been shown, the key is forced by `force_key_down()` or `force_key_up()`, or the event was refused.

## Remarks:
`key_down()` reports the key as held at once. `key_pressed()` and the `on_key_press` event report the press once events are processed, which happens in `wait()` or `refresh_window()`. The key stays held until you call `simulate_key_up()` for it or the player presses and releases it. To prevent the player from changing it, use `force_key_down()`. Simulating shift, control, alt or the Windows/command key also changes `keyboard_modifiers`.

This is useful to control a game that was written for the keyboard with something else, such as touch gestures, a gamepad or voice commands, and for tutorials and automated tests. It doesn't generate text for `get_characters()`.

Only your own program sees the key. You can't use this function to type into other programs.

## Example:
```NVGT
// Lets a gamepad play a game that only knows about the keyboard.
void main() {
	show_window("Example");
	joystick pad;
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Press space, or the bottom face button of your gamepad, to jump. Press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) simulate_key_down(KEY_SPACE);
		if (pad.button_released(JOYSTICK_BUTTON_A)) simulate_key_up(KEY_SPACE);
		if (key_pressed(KEY_SPACE)) screen_reader_output("Jump!", true);
	}
}
```
