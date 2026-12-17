# active
Indicates whether a gamepad is currently open and connected.

`bool active { get; }`

## Remarks:
This property is true if a gamepad has been successfully opened and is still connected. Check this property before attempting to read input from the controller, especially after creating a new joystick object or after some time has passed (the user might have disconnected the controller).
