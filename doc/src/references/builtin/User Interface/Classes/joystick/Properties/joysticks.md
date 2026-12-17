# joysticks
The number of gamepads currently connected to the system.

`uint joysticks { get; }`

## Remarks:
This property returns the count of gamepads recognized by SDL's gamepad system. This may differ from the total number of joystick devices if some connected devices are not recognized as standard gamepads.
