# refresh_joystick_list
Updates the internal list of connected gamepads.

`bool refresh_joystick_list();`

## Returns:
bool: always returns true.

## Remarks:
Call this method before `list_joysticks` if you want to detect gamepads that were connected or disconnected while your game was running. NVGT automatically handles hotplugging through SDL's event system, so this method is primarily provided for compatibility with BGT code.

In most cases, you don't need to call this method explicitly as NVGT's joystick system automatically tracks controller connections and disconnections.

## Example:
```NVGT
void main() {
	show_window("Refresh Test");
	joystick pad;
	screen_reader_output("Connect or disconnect a controller, then press space.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			pad.refresh_joystick_list();
			screen_reader_output("Found " + pad.joysticks + " controller(s)", true);
		}
	}
}
```
