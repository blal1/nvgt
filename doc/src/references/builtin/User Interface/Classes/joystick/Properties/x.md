# x
The current position of the left analog stick's X axis (horizontal).

`int x { get; }`

## Remarks:
Returns a value from 0 to 65535, with 32768 being the center position. Values below 32768 indicate left movement, values above 32768 indicate right movement.

Unlike BGT which used a range of -1000 to 1000, NVGT uses the full 16-bit range for greater precision.
