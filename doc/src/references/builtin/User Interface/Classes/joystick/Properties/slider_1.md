# slider_1
The value of the left trigger (LT/L2).

`int slider_1 { get; }`

## Remarks:
Returns a value from 0 (not pressed) to 65535 (fully pressed). On standard gamepads, this corresponds to the left analog trigger.

Triggers are scaled from their native SDL range (0-32767) to 0-65535 for consistency with other axis values.
