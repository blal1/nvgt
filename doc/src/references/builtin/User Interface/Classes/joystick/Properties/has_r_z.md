# has_r_z
Indicates whether the gamepad has a rotational Z axis.

`bool has_r_z { get; }`

## Remarks:
Standard gamepads do not typically have a rotational Z axis (rudder control), so this property always returns false for SDL gamepads. It is provided for compatibility with BGT code.
