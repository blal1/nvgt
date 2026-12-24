# active
Indicates whether a gamepad is currently open and connected.

`bool active { get; }`

## Remarks:
Check this property before attempting to read input from the controller, especially after creating a new joystick object. It becomes false if the user disconnects the controller. If the controller is connected again, this property stays false until you open the controller with the `set` method.
