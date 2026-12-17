# mouse_released
Checks if a mouse button was just released.

`bool mouse_released(uint8 button);`

## Arguments:
* uint8 button: the mouse button to check (1 = left, 2 = middle, 3 = right, etc.).

## Returns:
bool: true if the button was just released since the last check, false otherwise.

## Remarks:
This function returns true only once per button release, at the moment the button is let go. Like `mouse_pressed`, the released state is cleared after you read it.

## Example:
```NVGT
void main() {
	show_window("Mouse Release Demo");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (mouse_released(1))
			screen_reader_output("Left button released", true);
	}
}
```
