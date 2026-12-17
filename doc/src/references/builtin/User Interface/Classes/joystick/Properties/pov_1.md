# pov_1
The direction of the first POV hat (d-pad).

`int pov_1 { get; }`

## Remarks:
Returns the POV hat position as an SDL hat value (a bitmask of directions), or -1 if not available. Use the `pov_centered` method to check if the d-pad is in the neutral position.

Note: SDL hat values differ from BGT's hundredths-of-a-degree system. Use the d-pad button constants (`JOYSTICK_CONTROL_DPAD_UP`, etc.) with `button_down` for more intuitive d-pad handling.
