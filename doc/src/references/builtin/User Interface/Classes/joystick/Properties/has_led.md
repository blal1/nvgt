# has_led
Intended to indicate whether the controller has a light with a programmable color.

`bool has_led { get; }`

## Remarks:
At the moment, this property is always false, even for controllers that have such a light. Call the `set_led` method and check its return value instead.
