# joysticks
The number of gamepads currently connected to the system.

`uint joysticks { get; }`

## Remarks:
Only gamepads that this class can open are counted. This is the same number that `joystick_count()` returns. Other devices, such as flight sticks, are only included in the result of `joystick_count(false)`.
