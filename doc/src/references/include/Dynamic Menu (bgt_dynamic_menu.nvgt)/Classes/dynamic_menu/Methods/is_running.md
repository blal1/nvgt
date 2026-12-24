# is_running
Determines whether the menu is currently running.

`bool dynamic_menu::is_running();`

## Returns:
bool: true if the menu is running, false otherwise.

## Remarks:
Because `run` doesn't return until the menu closes, this can only be true in the callback or in another thread.
