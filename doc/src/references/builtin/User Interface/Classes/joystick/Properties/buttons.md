# buttons
The total number of buttons on the gamepad.

`uint buttons { get; }`

## Remarks:
For SDL gamepads, this returns the standard gamepad button count. Use constants from the `joystick_control_type` enum rather than raw indices for better cross-controller compatibility.
