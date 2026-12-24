# menu callbacks
The signatures of the functions that a menu can call. Both are declared inside the `menu` class.

1. `funcdef void menu::menu_callback(menu@, string);`
2. `funcdef void menu::menu_item_selected_callback(menu@, int);`

## Arguments (1):
* menu@: the menu that is being monitored.
* string: the value of its `background_callback_data` property.

## Arguments (2):
* menu@: the menu in which the user is moving.
* int: the index of the item that the user has moved to.

## Remarks:
See the `background_callback` and `item_selected_callback` properties for examples.
