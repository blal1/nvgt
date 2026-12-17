# joystick_power_state
Constants describing the battery or power status of a gamepad.

* JOYSTICK_POWER_ERROR = -1: Unable to determine power status.
* JOYSTICK_POWER_UNKNOWN = 0: Power status is unknown.
* JOYSTICK_POWER_ON_BATTERY = 1: The controller is running on battery power.
* JOYSTICK_POWER_NO_BATTERY = 2: The controller does not have a battery (wired only).
* JOYSTICK_POWER_CHARGING = 3: The controller battery is currently charging.
* JOYSTICK_POWER_CHARGED = 4: The controller battery is fully charged.

## Remarks:
These values appear in the `state` property of `joystick_power_info`, which you can get from `joystick.power_info`. Use `state_name` on the power info object to get a human-readable description.

## Example:
```NVGT
void main() {
	show_window("Power Check");
	joystick pad;
	if (!pad.active) return;
	joystick_power_info power = pad.power_info;
	if (power.state == JOYSTICK_POWER_ON_BATTERY && power.percentage >= 0 && power.percentage < 20)
		screen_reader_output("Warning: Controller battery is low!", true);
}
```
