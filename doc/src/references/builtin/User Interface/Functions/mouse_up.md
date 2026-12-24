# mouse_up
Checks if a mouse button is currently not pressed.

`bool mouse_up(uint8 button);`

## Arguments:
* uint8 button: the mouse button to check (1 = left, 2 = middle, 3 = right, 4 and 5 = extra side buttons).

## Returns:
bool: true if the button is currently not pressed, false if it is held down.

## Remarks:
This is the logical opposite of `mouse_down`. It returns true when the button is in its resting (unpressed) state.

## Example:
```NVGT
void main() {
	show_window("Mouse Up Demo");
	screen_reader_output("Hold left button to pause counter", true);
	int count = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(100);
		if (mouse_up(1)) {
			count++;
			screen_reader_output(count + "", false);
		}
	}
}
```
