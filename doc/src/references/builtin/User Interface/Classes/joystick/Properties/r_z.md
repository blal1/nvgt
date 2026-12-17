# r_z
The rotational Z axis value.

`int r_z { get; }`

## Remarks:
Standard gamepads do not have a rotational Z axis (rudder control). This property always returns 32768 (the centered position) and is provided for compatibility with BGT code that might reference it.
