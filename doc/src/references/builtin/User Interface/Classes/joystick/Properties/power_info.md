# power_info
Battery status information for the controller.

`joystick_power_info power_info { get; }`

## Remarks:
Returns a `joystick_power_info` structure containing the battery state and charge percentage. Use this to warn players when their controller battery is low or to display battery status in your game's UI. If no gamepad is open, the state is JOYSTICK_POWER_ERROR and the percentage is -1.
