# joystick_power_info
A value type that holds battery status information for a gamepad.

1. `joystick_power_info();`
2. `joystick_power_info(int state, int percentage);`
3. `joystick_power_info(const joystick_power_info&in other);`

## Arguments (2):
* int state: one of the values in the `joystick_power_state` enum.
* int percentage: the battery level from 0 to 100, or -1 if it isn't known.

## Remarks:
This structure is returned by the `joystick.power_info` property and provides information about whether a controller is running on battery power, how much charge remains, or whether it is plugged in.

The `state` property contains a value from the `joystick_power_state` enum, while `percentage` indicates the battery level from 0 to 100 (or -1 if the percentage cannot be determined).

You can convert a `joystick_power_info` object directly to a string to get a human-readable description like "On Battery (75%)".

## Example:
```NVGT
void main() {
	show_window("Battery Check");
	joystick pad;
	if (!pad.active) {
		alert("Info", "No gamepad connected.");
		return;
	}
	joystick_power_info power = pad.power_info;
	alert("Battery Status", power.state_name + "\nCharge: " + (power.percentage >= 0 ? power.percentage + "%" : "Unknown"));
}
```
