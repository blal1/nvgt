# buttons
The total number of buttons in the standard gamepad layout.

`uint buttons { get; }`

## Remarks:
This is the same number for every gamepad, not how many buttons the controller really has, or 0 if no gamepad is open. Valid button indices go from 0 to this number minus 1. Use constants from the `joystick_control_type` enum rather than raw indices where possible.
