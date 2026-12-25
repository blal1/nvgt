# sdl_set_hint
Set an SDL hint to control low-level behavior.

`bool sdl_set_hint(const string&in hint, const string&in value, int priority = SDL_HINT_NORMAL);`

## Arguments:
* const string&in hint: the name of the hint.
* const string&in value: the value to set.
* int priority = SDL_HINT_NORMAL: the priority level (from the sdl_hint_priority enum).

## Returns:
bool: true if the hint was set, false if it wasn't, for example because it was already set with a higher priority or by an environment variable.

## Remarks:
SDL is the library NVGT uses for windows and input, and hints are its settings for various low-level behaviors. Most games never need them. See the SDL documentation for available hints and their possible values. It lists constants that begin with SDL_HINT_, while this function needs the string that the constant stands for, which is also given there.

Some hints must be set before the window is created to take effect.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	// Normally, gamepads are ignored while the window doesn't have the focus.
	sdl_set_hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
	show_window("Example");
	joystick pad;
	if (!pad.active) {
		alert("Error", "Please connect a gamepad and try again.");
		return;
	}
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Switch to another window and press the bottom face button of the gamepad. Press escape in this window to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) screen_reader_output("Button pressed", true);
	}
}
```
