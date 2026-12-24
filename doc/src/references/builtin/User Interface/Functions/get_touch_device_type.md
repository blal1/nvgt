# get_touch_device_type
Determine the type of a touch device given its ID.

`touch_device_type get_touch_device_type(uint64 device_id);`

## Arguments:
* uint64 device_id: the ID of the device, obtained from `get_touch_devices()` or passed to a touch event.

## Returns:
touch_device_type: the type of the given device, or TOUCH_DEVICE_TYPE_INVALID if a bad ID is given.

## Remarks:
Use this function to tell a touch screen from a trackpad. A game controlled with gestures on the screen might want to ignore a laptop's trackpad.

## Example:
```NVGT
void on_down(uint64 device, const touch_finger& finger) {
	touch_device_type type = get_touch_device_type(device);
	screen_reader_output(type == TOUCH_DEVICE_DIRECT ? "You touched a screen." : "You touched a trackpad.", true);
}
void main() {
	show_window("Example");
	on_touch_finger_down += on_down;
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Touch something. Press escape or back to exit.", true);
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) wait(5);
}
```
