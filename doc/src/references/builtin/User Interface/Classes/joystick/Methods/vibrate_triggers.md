# vibrate_triggers
Activates the vibration motors in the controller's triggers.

`bool vibrate_triggers(uint16 left, uint16 right, int duration);`

## Arguments:
* uint16 left: intensity of the left trigger's motor, 0 to 65535.
* uint16 right: intensity of the right trigger's motor, 0 to 65535.
* int duration: how long to vibrate in milliseconds.

## Returns:
bool: true if trigger vibration was started successfully, false if the controller doesn't support it or no controller is open.

## Remarks:
Some controllers, particularly Xbox One and newer Xbox controllers, have motors in the triggers themselves, in addition to the ones used by the `vibrate` method. They are suited to effects the player should feel in a finger, such as the recoil of a gun or the tension of a bowstring.

Use the return value of this method to find out whether the controller supports this. The `can_vibrate_triggers` property can't be used for this at the moment, because it is always false.

## Example:
```NVGT
void main() {
	show_window("Trigger vibration test");
	joystick pad;
	if (!pad.active || !pad.vibrate_triggers(20000, 20000, 200)) {
		alert("Info", "No gamepad with trigger vibration is connected.");
		return;
	}
	screen_reader_output("Pull the triggers to feel them vibrate, or press escape to exit.", true);
	timer update_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (update_timer.elapsed < 50) continue;
		update_timer.restart();
		// The further a trigger is pulled, the stronger it vibrates.
		pad.vibrate_triggers(pad.slider_1, pad.slider_2, 100);
	}
}
```
