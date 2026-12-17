# set
Opens a specific gamepad by index.

`bool set(int index);`

## Arguments:
* int index: the zero-based index of the gamepad to open, corresponding to the array returned by `list_joysticks`.

## Returns:
bool: true if the gamepad was successfully opened, false otherwise.

## Remarks:
Use this method to switch to a specific controller when multiple are connected. The index corresponds to the position in the array returned by `list_joysticks`, ranging from 0 to `joysticks - 1`.

When a joystick object is created, it automatically opens the user's preferred controller (if any are connected). Call this method only if you need to switch to a different one.

If the specified controller cannot be opened (for example, if the index is out of range or the controller was disconnected), this method returns false and the `active` property will be false.

## Example:
```NVGT
void main() {
	show_window("Controller Select");
	joystick pad;
	string[]@ names = pad.list_joysticks();
	if (names.length() < 2) {
		alert("Info", "Connect 2+ controllers to test switching.");
		return;
	}
	for (uint i = 0; i < names.length(); i++) {
		if (pad.set(i))
			screen_reader_output("Switched to: " + pad.name, true);
		wait(2000);
	}
}
```
