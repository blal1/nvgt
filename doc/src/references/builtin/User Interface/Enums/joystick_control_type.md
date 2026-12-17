# joystick_control_type
Constants representing standard gamepad buttons and controls, used with methods like `button_down` and `button_pressed`.

## Face Buttons:
* JOYSTICK_BUTTON_INVALID = -1: Invalid button index.
* JOYSTICK_BUTTON_A = 0: The bottom face button (A on Xbox, Cross on PlayStation).
* JOYSTICK_BUTTON_B = 1: The right face button (B on Xbox, Circle on PlayStation).
* JOYSTICK_BUTTON_X = 2: The left face button (X on Xbox, Square on PlayStation).
* JOYSTICK_BUTTON_Y = 3: The top face button (Y on Xbox, Triangle on PlayStation).

## Menu Buttons:
* JOYSTICK_BUTTON_BACK = 4: The back/select/share button.
* JOYSTICK_BUTTON_GUIDE = 5: The center guide/home button (Xbox button, PS button).
* JOYSTICK_BUTTON_START = 6: The start/options/menu button.
* JOYSTICK_BUTTON_MISC = 15: Miscellaneous button (share button on newer controllers).

## Stick Buttons:
* JOYSTICK_CONTROL_LEFT_STICK = 7: Pressing the left analog stick (L3).
* JOYSTICK_CONTROL_RIGHT_STICK = 8: Pressing the right analog stick (R3).

## Shoulder Buttons:
* JOYSTICK_CONTROL_LEFT_SHOULDER = 9: Left bumper (LB/L1).
* JOYSTICK_CONTROL_RIGHT_SHOULDER = 10: Right bumper (RB/R1).

## D-Pad:
* JOYSTICK_CONTROL_DPAD_UP = 11: D-pad up.
* JOYSTICK_CONTROL_DPAD_DOWN = 12: D-pad down.
* JOYSTICK_CONTROL_DPAD_LEFT = 13: D-pad left.
* JOYSTICK_CONTROL_DPAD_RIGHT = 14: D-pad right.

## Paddles (Xbox Elite, etc.):
* JOYSTICK_CONTROL_PADDLE1 = 16: Right upper paddle.
* JOYSTICK_CONTROL_PADDLE2 = 17: Left upper paddle.
* JOYSTICK_CONTROL_PADDLE3 = 18: Right lower paddle.
* JOYSTICK_CONTROL_PADDLE4 = 19: Left lower paddle.

## Other:
* JOYSTICK_CONTROL_TOUCHPAD = 20: Touchpad button (PlayStation controllers).

## Remarks:
Use these constants with `joystick.button_down()`, `joystick.button_pressed()`, and similar methods to check the state of specific buttons. The button indices follow the standard SDL gamepad layout, so they work consistently across different controller brands.

Note that triggers (LT/RT or L2/R2) are analog and accessed via the `slider_1` and `slider_2` properties rather than as buttons.

## Example:
```NVGT
void main() {
	show_window("Button Test");
	joystick pad;
	if (!pad.active) return;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) screen_reader_output("A pressed", true);
		if (pad.button_pressed(JOYSTICK_BUTTON_B)) screen_reader_output("B pressed", true);
		if (pad.button_pressed(JOYSTICK_CONTROL_DPAD_UP)) screen_reader_output("D-pad up", true);
		if (pad.button_pressed(JOYSTICK_CONTROL_LEFT_SHOULDER)) screen_reader_output("Left bumper", true);
	}
}
```
