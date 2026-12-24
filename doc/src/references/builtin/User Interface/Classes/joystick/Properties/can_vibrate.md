# can_vibrate
Indicates whether the controller has vibration motors.

`bool can_vibrate { get; }`

## Remarks:
This is about the two main motors, which the `vibrate` method uses. It is false while no gamepad is open. Use it for example to leave out a vibration setting that would do nothing.
