# preferred_joystick
Gets or sets which gamepad new joystick objects open.

`int preferred_joystick { get; set; }`

## Remarks:
The value is an index into the array returned by `list_joysticks`, and is 0 by default, meaning the first gamepad.

This setting is shared by all joystick objects, and lasts until your program ends. It only has an effect when a joystick object is created. To switch an existing object to another gamepad, use the `set` method. It is not taken from the user's system settings.
