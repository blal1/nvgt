# set_window_fullscreen
Make the main window fullscreen or return it to a normal window.

`bool set_window_fullscreen(bool fullscreen);`

## Arguments:
* bool fullscreen: whether the window should be fullscreen.

## Returns:
bool: true on success, false if there is no window or the change failed.

## Remarks:
On some platforms, the change is completed a moment after this function has returned.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	bool fullscreen = false;
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Press f to switch between fullscreen and a normal window, or escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_F) && set_window_fullscreen(!fullscreen)) {
			fullscreen = !fullscreen;
			screen_reader_output(fullscreen ? "Fullscreen" : "Normal window", true);
		}
	}
}
```
