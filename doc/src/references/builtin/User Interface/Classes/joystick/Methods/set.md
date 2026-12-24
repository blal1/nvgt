# set
Opens a specific gamepad by index.

`bool set(int index);`

## Arguments:
* int index: the zero-based index of the gamepad to open, corresponding to the array returned by `list_joysticks`.

## Returns:
bool: true if the gamepad was successfully opened, false if the index is out of range or the gamepad couldn't be opened.

## Remarks:
Use this method to switch to a specific controller when multiple are connected. The index corresponds to the position in the array returned by `list_joysticks`, ranging from 0 to `joysticks - 1`.

When a joystick object is created, it automatically opens the preferred controller if it is connected. Call this method to switch to a different one, or to open a controller that was connected later.

The controller that was open before is always closed, even if this method fails. After a failure, the `active` property is false. You can pass -1 on purpose to close the controller. Buttons that were pressed on the previous controller are not carried over to the new one.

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
