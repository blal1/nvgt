# sliders
The number of slider controls (triggers) on the controller.

`uint sliders { get; }`

## Remarks:
This is always 2 while a gamepad is open, representing the left and right analog triggers (LT/RT or L2/R2), and 0 otherwise. Access trigger values through the `slider_1` and `slider_2` properties.
