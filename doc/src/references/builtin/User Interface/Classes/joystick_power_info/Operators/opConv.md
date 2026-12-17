# opConv
Explicitly converts a joystick_power_info to a string.

`string opConv() const;`

## Returns:
string: a human-readable description including both the state name and percentage, such as "On Battery (75%)".

## Remarks:
This explicit conversion operator calls the `to_string()` method. Use it when you want to convert to a string in a context where implicit conversion does not apply.

## Example:
```nvgt
void main() {
	show_window("Power Check");
	joystick pad;
	if (!pad.active) {
		alert("Info", "No gamepad connected.");
		return;
	}
	joystick_power_info power = pad.power_info;
	string status = string(power); // Explicit conversion
	alert("Battery Status", status);
}
```
