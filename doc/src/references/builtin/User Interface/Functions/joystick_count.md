# joystick_count
Returns the number of gamepads currently connected.

`int joystick_count(bool gamepads_only = true);`

## Arguments:
* bool gamepads_only = true: if true, only count devices recognized as standard gamepads. If false, count all joystick devices.

## Returns:
int: the number of connected joysticks/gamepads.

## Remarks:
This function provides a quick way to check how many controllers are connected without creating a joystick object. With `gamepads_only` set to true (the default), it counts only devices that SDL recognizes as standard gamepads with known button mappings. Set it to false to count all joystick devices, including those that might not have standard mappings.

## Example:
```NVGT
void main() {
	int pads = joystick_count(true);
	int all = joystick_count(false);
	alert("Controllers", "Gamepads: " + pads + "\nAll joysticks: " + all);
}
```
