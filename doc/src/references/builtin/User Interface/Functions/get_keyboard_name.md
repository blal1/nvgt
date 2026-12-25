# get_keyboard_name
Gets the name of a keyboard device by its ID.

`string get_keyboard_name(uint id);`

## Arguments:
* uint id: the keyboard device ID, obtained from `get_keyboards()`.

## Returns:
string: the name of the keyboard, or an empty string if the ID is invalid.

## Remarks:
Use this function in conjunction with `get_keyboards()` to identify specific keyboard devices when multiple keyboards are connected.

## Example:
```NVGT
void main() {
	show_window("Keyboards"); // Without a window, the list is always empty.
	uint[]@ keyboards = get_keyboards();
	if (keyboards.length() == 0) {
		alert("Info", "No keyboards detected.");
		return;
	}
	string info = "Keyboards:\n";
	for (uint i = 0; i < keyboards.length(); i++)
		info += get_keyboard_name(keyboards[i]) + "\n";
	alert("Keyboards", info);
}
```
