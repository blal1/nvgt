# list_joysticks
Returns a list of names of all connected gamepads.

`string[]@ list_joysticks();`

## Returns:
string[]@: an array of gamepad names. The index in this array corresponds to the index used by the `set` method.

## Remarks:
Use this method to let users choose which controller to use when multiple are connected. Only gamepads that the joystick class can open are listed.

The list is up to date each time you call this method, as long as your game calls `wait()` regularly. If a gamepad is unplugged or plugged in, the indices of the others can change, so get a new list just before you call `set`.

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
