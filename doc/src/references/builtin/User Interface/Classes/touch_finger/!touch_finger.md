# touch_finger
A value type representing a single touch point on a touchscreen or trackpad.

## Remarks:
The `touch_finger` structure contains information about a single finger touching a touch device. You receive these objects from the `query_touch_device` function or through touch event callbacks.

All properties are read-only. The `x` and `y` coordinates are normalized to the range 0.0 to 1.0, where (0, 0) is the top-left corner of the touch surface. The `pressure` value ranges from 0.0 (no pressure) to 1.0 (maximum pressure), though not all devices support pressure sensitivity.

Each finger has a unique `id` that persists for the duration of the touch. You can track individual fingers by comparing their IDs across frames.

## Example:
```NVGT
void main() {
	show_window("Touch Demo");
	screen_reader_output("Touch the screen, or press escape to exit.", true);
	timer report_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (report_timer.elapsed < 1000) continue; // Report once per second.
		report_timer.restart();
		touch_finger[]@ fingers = query_touch_device();
		if (fingers.length() == 0) continue;
		string info = fingers.length() + (fingers.length() == 1 ? " finger: " : " fingers: ");
		for (uint i = 0; i < fingers.length(); i++)
			info += round(fingers[i].x * 100, 0) + " percent across and " + round(fingers[i].y * 100, 0) + " percent down. ";
		screen_reader_output(info, true);
	}
}
```
