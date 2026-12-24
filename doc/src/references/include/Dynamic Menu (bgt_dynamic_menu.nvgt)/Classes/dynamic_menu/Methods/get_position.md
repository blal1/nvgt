# get_position
Returns the position of the user in the menu.

`int dynamic_menu::get_position();`

## Returns:
int: the position of the focused item, starting from 1, 0 if none is focused yet, or -1 if the menu isn't running.

## Remarks:
Because `run` doesn't return until the menu closes, this is only of use in the callback.
