# get_mice
Returns an array of IDs for all connected mouse devices.

`uint[]@ get_mice();`

## Returns:
uint[]@: an array of mouse device IDs. It is empty until the window has been shown with `show_window()`.

## Remarks:
This function detects all connected mouse devices. Use `get_mouse_name()` to get the name of each device.

## Example:
```NVGT
void main() {
	show_window("Mice"); // Without a window, the list is always empty.
	uint[]@ mice = get_mice();
	alert("Mice", "Found " + mice.length() + " mouse device(s).");
}
```
