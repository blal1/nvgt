# stop_text_input
Disables text input mode.

`bool stop_text_input();`

## Returns:
bool: true if text input was successfully stopped, false otherwise.

## Remarks:
Call this function when you're done accepting text input from the user. On platforms with on-screen keyboards, this will hide the virtual keyboard.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Text Input Toggle");
	screen_reader_output("Press T to toggle text input, escape to exit.", true);
	bool input_active = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_T)) {
			if (input_active) {
				stop_text_input();
				screen_reader_output("Text input stopped", true);
			} else {
				start_text_input();
				screen_reader_output("Text input started", true);
			}
			input_active = !input_active;
		}
	}
	if (input_active) stop_text_input();
}
```
