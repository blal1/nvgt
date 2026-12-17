# can_vibrate
Indicates whether the controller supports rumble/vibration.

`bool can_vibrate { get; }`

## Remarks:
Check this property before calling the `vibrate` method. Most modern controllers support vibration, but some third-party or older controllers may not.
