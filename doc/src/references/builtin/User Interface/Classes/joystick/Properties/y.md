# y
The current position of the left analog stick's Y axis (vertical).

`int y { get; }`

## Remarks:
Returns a value from 0 to 65535, with 32768 being the center position. Values below 32768 indicate upward/forward movement, values above 32768 indicate downward/backward movement.

Note that forward stick movement produces lower values, following standard graphics coordinate convention where up/forward is negative.
