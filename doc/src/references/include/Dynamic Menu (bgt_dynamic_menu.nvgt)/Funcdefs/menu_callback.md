# menu_callback
The signature of the function that is passed to `dynamic_menu::set_callback`.

`funcdef int menu_callback(dynamic_menu@, string);`

## Arguments:
* dynamic_menu@: the menu that is running.
* string: the user data passed to `set_callback`.

## Returns:
int: 0 to continue, or any other value to close the menu and make `run` return that value.

## Remarks:
See `set_callback` for an example.
