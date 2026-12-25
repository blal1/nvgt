# get_mouse_name
Gets the name of a mouse device by its ID.

`string get_mouse_name(uint id);`

## Arguments:
* uint id: the mouse device ID, obtained from `get_mice()`.

## Returns:
string: the name of the mouse, or an empty string if the ID is invalid.

## Remarks:
Use this function in conjunction with `get_mice()` to identify specific mouse devices when multiple mice are connected.

## Example:
```NVGT
void main() {
	show_window("Mice"); // Without a window, the list is always empty.
	uint[]@ mice = get_mice();
	if (mice.length() == 0) {
		alert("Info", "No mice detected.");
		return;
	}
	string info = "Mice:\n";
	for (uint i = 0; i < mice.length(); i++)
		info += get_mouse_name(mice[i]) + "\n";
	alert("Mice", info);
}
```
