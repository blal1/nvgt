# joystick_count
Returns the number of gamepads or joysticks currently connected.

`int joystick_count(bool gamepads_only = true);`

## Arguments:
* bool gamepads_only = true: if true, only count devices with a known gamepad layout. If false, count every joystick device, including flight sticks, steering wheels and unrecognized gamepads.

## Returns:
int: the number of connected devices.

## Remarks:
This is a quick way to find out whether a controller is connected without creating a joystick object. The joystick class can only open the devices that are counted when gamepads_only is true. If the number is higher with false, the user has a device that NVGT can detect but not read.

## Example:
```NVGT
void main() {
	int pads = joystick_count();
	int all = joystick_count(false);
	alert("Controllers", "Usable gamepads: " + pads + "\nAll joystick devices: " + all);
}
```
