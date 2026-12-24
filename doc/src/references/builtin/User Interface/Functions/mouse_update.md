# mouse_update
Updates the relative mouse movement values.

`void mouse_update();`

## Remarks:
This function recalculates the `MOUSE_X`, `MOUSE_Y`, and `MOUSE_Z` global properties based on how far the mouse has moved since the last call. Call this function once per frame in your game loop, after `wait()`, then read those properties.

The movement values represent how far the mouse moved since the last call. If you don't call this function, `MOUSE_X`, `MOUSE_Y`, and `MOUSE_Z` will remain at their previous values.

Calling `mouse_update()` more than once per frame splits the movement between calls, so later calls see smaller values. For best results, call it exactly once per frame.

Note: This function does not affect `MOUSE_ABSOLUTE_X`, `MOUSE_ABSOLUTE_Y`, and `MOUSE_ABSOLUTE_Z`, which are updated automatically as input arrives. The functions that check mouse buttons don't need it either.

In BGT, this function returned a bool and took the mouse away from other programs. NVGT leaves the mouse free unless you enable `mouse_relative_mode` or `mouse_grab`, and games that turn the player with the mouse should enable the former.

## Example:
```NVGT
void main() {
	show_window("Mouse Movement");
	screen_reader_output("Move the mouse. Press escape to exit.", true);
	timer report_timer;
	float total_x = 0, total_y = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		mouse_update();
		total_x += MOUSE_X;
		total_y += MOUSE_Y;
		// The mouse can move on every iteration, so add up the movement and speak it once per second.
		if (report_timer.elapsed < 1000) continue;
		report_timer.restart();
		if (total_x != 0 || total_y != 0)
			screen_reader_output("Moved: " + round(total_x, 1) + ", " + round(total_y, 1), true);
		total_x = total_y = 0;
	}
}
```
