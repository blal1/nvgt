# get_keyboards
Returns an array of IDs for all connected keyboard devices.

`uint[]@ get_keyboards();`

## Returns:
uint[]@: an array of keyboard device IDs.

## Remarks:
Most systems have only one keyboard, but this function allows you to detect multiple keyboards if present. Use `get_keyboard_name()` to get the name of each device.

## Example:
```NVGT
void main() {
	uint[]@ keyboards = get_keyboards();
	alert("Keyboards", "Found " + keyboards.length() + " keyboard(s).");
}
```
