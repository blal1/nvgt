# r_y
The current position of the right analog stick's Y axis (vertical).

`int r_y { get; }`

## Remarks:
Returns a value from 0 to 65535, with 32768 being the center position. Values below 32768 indicate upward movement, values above 32768 indicate downward movement.
