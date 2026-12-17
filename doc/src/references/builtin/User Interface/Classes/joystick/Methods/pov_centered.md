# pov_centered
Checks if a POV hat (d-pad) is in the centered position.

`bool pov_centered(int pov);`

## Arguments:
* int pov: the index of the POV hat to check (0-3).

## Returns:
bool: true if the POV hat is centered (not being pressed in any direction), false otherwise.

## Remarks:
POV (Point of View) hats are typically the d-pad on modern controllers. When no direction is pressed, the POV is considered centered. Use this method to check if the user has released the d-pad.

Most controllers only have one POV hat (index 0), which is the d-pad.

## Example:
```NVGT
void main() {
	show_window("D-pad Test");
	joystick pad;
	if (!pad.active) return;
	bool was_centered = true;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		bool centered = pad.pov_centered(0);
		if (centered && !was_centered)
			screen_reader_output("D-pad released", true);
		else if (!centered && was_centered)
			screen_reader_output("D-pad pressed", true);
		was_centered = centered;
	}
}
```
