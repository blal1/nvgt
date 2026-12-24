# button_down
Checks if a specific button on the gamepad is currently held down.

`bool button_down(int button);`

## Arguments:
* int button: the button index to check. Use constants from the `joystick_control_type` enum.

## Returns:
bool: true if the button is currently held down, false otherwise.

## Remarks:
Unlike `button_pressed`, which returns true only once when a button is first pushed, `button_down` continues returning true for as long as the button remains held. Use `button_down` for actions that should repeat while held (like movement), and `button_pressed` for one-shot actions (like jumping or shooting).

## Example:
```NVGT
void main() {
	show_window("Hold Test");
	joystick pad;
	if (!pad.active) {
		alert("Error", "Please connect a gamepad and try again.");
		return;
	}
	timer fire_timer;
	int shots = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		// Fire 4 times per second while the bottom face button is held.
		if (pad.button_down(JOYSTICK_BUTTON_A) && fire_timer.elapsed >= 250) {
			fire_timer.restart();
			shots++;
			screen_reader_output("Shot " + shots, true);
		}
	}
}
```
