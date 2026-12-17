# mouse_update
Updates the relative mouse movement values.

`void mouse_update();`

## Remarks:
This function recalculates the `MOUSE_X`, `MOUSE_Y`, and `MOUSE_Z` global properties based on how far the mouse has moved since the last call. Call this function once per frame in your game loop, after `wait()`, then read those properties.

The movement values represent how far the mouse moved since the last call. If you don't call this function, `MOUSE_X`, `MOUSE_Y`, and `MOUSE_Z` will remain at their previous values.

Calling `mouse_update()` more than once per frame splits the movement between calls, so later calls see smaller values. For best results, call it exactly once per frame.

Note: This function does not affect `MOUSE_ABSOLUTE_X`, `MOUSE_ABSOLUTE_Y`, and `MOUSE_ABSOLUTE_Z`, which are updated automatically as input arrives.

## Example:
```NVGT
void main() {
	show_window("Mouse Movement");
	screen_reader_output("Move the mouse. Press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		mouse_update();
		if (MOUSE_X != 0 || MOUSE_Y != 0)
			screen_reader_output("Moved: " + round(MOUSE_X, 1) + ", " + round(MOUSE_Y, 1), false);
	}
}
```
