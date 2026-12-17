# preferred_joystick
Gets or sets the globally preferred gamepad index.

`int preferred_joystick { get; set; }`

## Remarks:
This property affects which gamepad is automatically opened when new joystick objects are created. The value corresponds to the index used by `list_joysticks` and `set`.

This is a global setting that affects all joystick objects, not just the one you read or write it from.
