# refresh_joystick_list
Does nothing, and is only provided for compatibility with BGT code.

`bool refresh_joystick_list();`

## Returns:
bool: always returns true.

## Remarks:
In BGT, this method had to be called to detect gamepads that were connected or disconnected while the game was running. NVGT does this automatically whenever events are processed, which happens in `wait()` and `refresh_window()`. The `joysticks` property and the `list_joysticks` method are always up to date.

Unlike in BGT, calling this method doesn't close the gamepad that is open. To open a newly connected gamepad, call `set`.
