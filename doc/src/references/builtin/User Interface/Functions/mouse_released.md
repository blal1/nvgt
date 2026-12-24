# mouse_released
Checks if a mouse button was just released.

`bool mouse_released(uint8 button);`

## Arguments:
* uint8 button: the mouse button to check (1 = left, 2 = middle, 3 = right, 4 and 5 = extra side buttons).

## Returns:
bool: true once for each release of the button, false otherwise.

## Remarks:
By default, the released state is cleared after you read it, as it is with `mouse_pressed()`. See `legacy_input_mode` to make every call within one frame return the same result instead.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Hold the left mouse button to draw your bow and release it to shoot. Press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (mouse_pressed(1)) screen_reader_output("Drawing", true);
		if (mouse_released(1)) screen_reader_output("Shot!", true);
	}
}
```
