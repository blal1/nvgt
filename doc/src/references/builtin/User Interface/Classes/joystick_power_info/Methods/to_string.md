# to_string
Converts the power info to a human-readable string.

`string to_string() const;`

## Returns:
string: a description including both the state name and percentage, such as "On Battery (75%)".

## Remarks:
If the percentage isn't known, it is left out, as in "Unknown".

This method is also called when you implicitly convert a `joystick_power_info` to a string.
