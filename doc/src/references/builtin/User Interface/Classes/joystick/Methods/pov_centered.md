# pov_centered
Checks if a POV hat (d-pad) is in the centered position.

`bool pov_centered(int pov);`

## Arguments:
* int pov: the index of the POV hat to check, from 0 to 3. Note that BGT numbered hats from 1.

## Returns:
bool: true if the POV hat is centered (not being pressed in any direction) or if the controller doesn't have this hat, false otherwise.

## Remarks:
Many controllers report their d-pad as four buttons and have no POV hat at all, in which case this method always returns true. Check the `povs` property to find out. To read the d-pad on every controller, use the button methods with `JOYSTICK_CONTROL_DPAD_UP`, `JOYSTICK_CONTROL_DPAD_DOWN`, `JOYSTICK_CONTROL_DPAD_LEFT` and `JOYSTICK_CONTROL_DPAD_RIGHT`.

## Example:
```NVGT
void main() {
	show_window("POV hat test");
	joystick pad;
	if (!pad.active || pad.povs == 0) {
		alert("Info", "No gamepad with a POV hat is connected.");
		return;
	}
	bool was_centered = true;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		bool centered = pad.pov_centered(0);
		if (centered != was_centered) screen_reader_output(centered ? "Released" : "Pressed", true);
		was_centered = centered;
	}
}
```
