# r_x
The current position of the right analog stick's X axis (horizontal).

`int r_x { get; }`

## Remarks:
Returns a value from 0 to 65535, with 32768 being the center position. Values below 32768 indicate left movement, values above 32768 indicate right movement.

The "r_" prefix stands for "rotational" in traditional joystick terminology, but on standard gamepads this represents the right analog stick.
