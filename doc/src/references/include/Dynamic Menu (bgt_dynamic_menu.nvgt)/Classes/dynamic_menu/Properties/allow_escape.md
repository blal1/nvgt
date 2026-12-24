# allow_escape
Can the user leave the menu with escape or the cancel button of the joystick?

`bool dynamic_menu::allow_escape;`

## Remarks:
This is true by default, and `run` returns 0 in that case. When it's false, the user must choose an item.
