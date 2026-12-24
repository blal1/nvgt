# povs
The number of POV (Point of View) hats on the controller.

`uint povs { get; }`

## Remarks:
A POV hat is a small direction control, usually the d-pad. Many modern controllers report their d-pad as four buttons instead, in which case this property is 0. Therefore, the most reliable way to read the d-pad is `button_down` or `button_pressed` with constants such as `JOYSTICK_CONTROL_DPAD_UP`.
