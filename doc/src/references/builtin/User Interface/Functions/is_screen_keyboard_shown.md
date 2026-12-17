# is_screen_keyboard_shown
Checks if the on-screen keyboard is currently visible.

`bool is_screen_keyboard_shown();`

## Returns:
bool: true if the on-screen keyboard is shown, false otherwise.

## Remarks:
This function is primarily useful on mobile devices and tablets where an on-screen keyboard appears when text input is needed. Use it to adjust your game's layout when the keyboard appears.

You can check if on-screen keyboard support is available on the current platform via the `SCREEN_KEYBOARD_SUPPORTED` global property.

## Example:
```NVGT
void main() {
	show_window("Keyboard Check");
	if (!SCREEN_KEYBOARD_SUPPORTED) {
		screen_reader_output("On-screen keyboard not supported on this platform.", true);
		return;
	}
	start_text_input();
	screen_reader_output("Keyboard shown: " + (is_screen_keyboard_shown() ? "yes" : "no"), true);
}
```
