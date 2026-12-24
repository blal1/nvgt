# can_vibrate
Indicates whether the controller might support vibration.

`bool can_vibrate { get; }`

## Remarks:
At the moment, this property is true whenever a gamepad is open, even if it has no vibration motors. To find out whether vibration really works, check the return value of the `vibrate` method.
