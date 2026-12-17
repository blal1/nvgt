# list_joysticks
Returns a list of names of all connected gamepads.

`string[]@ list_joysticks();`

## Returns:
string[]@: an array of gamepad names. The index in this array corresponds to the index used by the `set` method.

## Remarks:
Use this method to let users choose which controller to use when multiple are connected. The array index matches the index parameter for the `set` method.

If a gamepad is unplugged or plugged in while your game is running, call `refresh_joystick_list` before calling this method again to get an updated list.

## Example:
```NVGT
void main() {
	show_window("Controller List");
	joystick pad;
	string[]@ names = pad.list_joysticks();
	if (names.length() == 0) {
		alert("Info", "No controllers found.");
		return;
	}
	string list = "Connected controllers:\n";
	for (uint i = 0; i < names.length(); i++)
		list += (i + 1) + ". " + names[i] + "\n";
	alert("Controllers", list);
}
```
