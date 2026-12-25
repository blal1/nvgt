# joystick_type
Constants identifying the type or brand of a connected gamepad.

* JOYSTICK_TYPE_UNKNOWN = 0: The controller type could not be determined.
* JOYSTICK_TYPE_STANDARD = 1: A generic gamepad with standard button layout.
* JOYSTICK_TYPE_XBOX360 = 2: An Xbox 360 controller.
* JOYSTICK_TYPE_XBOX1 = 3: An Xbox One or Xbox Series controller.
* JOYSTICK_TYPE_PS3 = 4: A PlayStation 3 controller.
* JOYSTICK_TYPE_PS4 = 5: A PlayStation 4 (DualShock 4) controller.
* JOYSTICK_TYPE_PS5 = 6: A PlayStation 5 (DualSense) controller.
* JOYSTICK_TYPE_NINTENDO_SWITCH_PRO = 7: A Nintendo Switch Pro Controller.
* JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_LEFT = 8: A Nintendo Switch Left Joy-Con.
* JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT = 9: A Nintendo Switch Right Joy-Con.
* JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_PAIR = 10: A pair of Nintendo Switch Joy-Cons used together.

## Remarks:
You can retrieve the controller type from the `joystick.type` property. This can be useful for controller-specific button prompts (for example "Press cross" on PlayStation and "Press A" on Xbox, which are both JOYSTICK_BUTTON_A), or for enabling features specific to certain controllers.

## Example:
```NVGT
void main() {
	show_window("Controller Type");
	joystick pad;
	if (!pad.active) {
		alert("Info", "No controller connected.");
		return;
	}
	string type_name;
	switch (pad.type) {
		case JOYSTICK_TYPE_XBOX360: type_name = "Xbox 360"; break;
		case JOYSTICK_TYPE_XBOX1: type_name = "Xbox One/Series"; break;
		case JOYSTICK_TYPE_PS3: type_name = "PlayStation 3"; break;
		case JOYSTICK_TYPE_PS4: type_name = "PlayStation 4"; break;
		case JOYSTICK_TYPE_PS5: type_name = "PlayStation 5"; break;
		case JOYSTICK_TYPE_NINTENDO_SWITCH_PRO: type_name = "Switch Pro"; break;
		default: type_name = "Generic/Unknown"; break;
	}
	alert("Controller", pad.name + "\nType: " + type_name);
}
```
