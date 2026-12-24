# monitor
Monitors the menu; handles keyboard input, the callbacks, sounds and more. Should be called in a loop as long as the menu is active.

`bool menu::monitor();`

## Returns:
bool: true if the menu should keep running, or false if it has been exited or if an option has been selected.

## Remarks:
When this returns false, look at `selected_item` or `selected_item_id` before you call it again, since each call resets them.

Don't forget to `wait` a few milliseconds in your loop. If you have nothing else to do in it, call `run` instead.
