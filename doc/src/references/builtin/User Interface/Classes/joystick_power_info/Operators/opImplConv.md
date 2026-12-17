# opImplConv
Implicitly converts a joystick_power_info to a string.

`string opImplConv() const;`

## Returns:
string: a human-readable description including both the state name and percentage, such as "On Battery (75%)".

## Remarks:
This implicit conversion operator allows you to use a `joystick_power_info` directly where a string is expected, such as in string concatenation or when passing to functions that accept strings. It calls the `to_string()` method.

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
	alert("Battery Status", "Power info: " + power); // Implicit conversion in concatenation
}
```
