# text_input_active
Checks if text input mode is currently enabled.

`bool text_input_active();`

## Returns:
bool: true if text input mode is active, false otherwise.

## Remarks:
Use this function to check whether `start_text_input()` has been called and text input is currently being processed.

## Example:
```NVGT
void main() {
	show_window("Check Text Input");
	screen_reader_output("Text input active: " + (text_input_active() ? "yes" : "no"), true);
	start_text_input();
	screen_reader_output("After start: " + (text_input_active() ? "yes" : "no"), true);
	stop_text_input();
	screen_reader_output("After stop: " + (text_input_active() ? "yes" : "no"), true);
}
```
