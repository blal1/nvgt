# can_vibrate_triggers
Intended to indicate whether the controller has vibration motors in its triggers.

`bool can_vibrate_triggers { get; }`

## Remarks:
At the moment, this property is always false, even for controllers that support it. Call the `vibrate_triggers` method and check its return value instead.
