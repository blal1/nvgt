# joystick_bind_type
Constants identifying how a gamepad control is physically mapped on the underlying device.

* JOYSTICK_BIND_TYPE_NONE = 0: No binding exists.
* JOYSTICK_BIND_TYPE_BUTTON = 1: The control is bound to a physical button.
* JOYSTICK_BIND_TYPE_AXIS = 2: The control is bound to an analog axis.
* JOYSTICK_BIND_TYPE_HAT = 3: The control is bound to a hat switch (d-pad).

## Remarks:
These constants describe the physical input type that a gamepad control maps to on the raw joystick device. Most games will not need to use these values directly, as NVGT's joystick class abstracts away these hardware differences.
