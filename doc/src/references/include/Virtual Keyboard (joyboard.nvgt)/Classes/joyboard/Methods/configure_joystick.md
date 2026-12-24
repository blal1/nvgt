# configure_joystick
Choose the controller that can be used along with the keyboard.

`void joyboard::configure_joystick(joystick@ j);`

## Arguments:
* `joystick@ j`: The controller, or null to only listen to the keyboard.

## Remarks:
A controller that is not connected is ignored.
