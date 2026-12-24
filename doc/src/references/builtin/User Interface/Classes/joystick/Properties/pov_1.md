# pov_1
The direction of the first POV hat.

`int pov_1 { get; }`

## Remarks:
The value is -1 if the controller doesn't have this hat, 0 if it is centered, and otherwise a combination of these numbers:
* 1: up
* 2: right
* 4: down
* 8: left

For example, 3 means up and right. This differs from BGT, which returned an angle in hundredths of a degree.

Many controllers report their d-pad as buttons and have no POV hat, so this property is -1 for them. To read the d-pad on every controller, use `button_down` or `button_pressed` with constants such as `JOYSTICK_CONTROL_DPAD_UP`.
