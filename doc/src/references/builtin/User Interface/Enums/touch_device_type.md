# touch_device_type
These are the possible types of touch input devices, returned by `get_touch_device_type()`.

* TOUCH_DEVICE_TYPE_INVALID: returned if an invalid ID is passed to `get_touch_device_type()`.
* TOUCH_DEVICE_DIRECT: a touch screen, where the coordinates of a finger are relative to the window.
* TOUCH_DEVICE_INDIRECT_ABSOLUTE: a trackpad that reports the position of a finger on the device.
* TOUCH_DEVICE_INDIRECT_RELATIVE: a trackpad that reports positions relative to the mouse cursor.
