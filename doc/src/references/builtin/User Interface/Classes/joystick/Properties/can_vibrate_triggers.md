# can_vibrate_triggers
Indicates whether the controller has rumble motors in its triggers.

`bool can_vibrate_triggers { get; }`

## Remarks:
Trigger rumble is a feature found primarily in Xbox One and newer Xbox controllers. Check this property before calling `vibrate_triggers`.
