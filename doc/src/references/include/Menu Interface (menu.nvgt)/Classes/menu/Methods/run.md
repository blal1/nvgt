# run
Runs the menu until the user chooses an item or leaves.

`int menu::run();`

## Returns:
int: the index of the chosen item, starting from 0, or -1 if the user pressed escape.

## Remarks:
Nothing else in your program happens during this time, except for the callbacks of the menu. The return value is the same as the `selected_item` property.
