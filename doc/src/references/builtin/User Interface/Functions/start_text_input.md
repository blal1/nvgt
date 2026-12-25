# start_text_input
Enables text input mode, allowing the input of characters.

`bool start_text_input();`

## Returns:
bool: true if text input was successfully started, false otherwise.

## Remarks:
When text input is active, the system will generate text input events that can be retrieved using `get_characters()`. On platforms with on-screen keyboards (like mobile devices), this may also show the virtual keyboard.

Text input mode processes keyboard input differently than raw key events. While raw key events tell you which physical keys are pressed, text input mode handles things like shift states, dead keys for accents, and input method editors (IMEs) for languages like Chinese and Japanese.

Call `stop_text_input()` when you're done accepting text input.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Text Input Demo");
	start_text_input();
	screen_reader_output("Type something, then press escape.", true);
	string text = "";
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		string chars = get_characters();
		if (chars.length() > 0) {
			text += chars;
			screen_reader_output(chars, false);
		}
	}
	stop_text_input();
	alert("You typed", text);
}
```
