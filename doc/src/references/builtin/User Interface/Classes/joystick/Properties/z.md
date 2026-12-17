# z
The Z axis value, mapped to the right analog stick's Y axis.

`int z { get; }`

## Remarks:
In NVGT's joystick class, the Z axis is mapped to the right stick's vertical axis for compatibility with BGT code. Returns a value from 0 to 65535, centered at 32768.

For more direct access to the right stick, use `r_x` and `r_y` instead.
