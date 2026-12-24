# get_touch_device_name
Determine the name of a touch device given its ID.

`string get_touch_device_name(uint64 device_id);`

## Arguments:
* uint64 device_id: the ID of the device, obtained from `get_touch_devices()` or passed to a touch event.

## Returns:
string: the name of the given device, or an empty string on failure.

## Example:
```NVGT
void main() {
	show_window("Example");
	uint64[]@ devices = get_touch_devices();
	if (@devices == null || devices.length() == 0) {
		alert("Info", "There are no touch devices, or none has been used yet.");
		return;
	}
	string list;
	for (uint i = 0; i < devices.length(); i++)
		list += get_touch_device_name(devices[i]) + "\n";
	alert("Touch devices", list);
}
```
