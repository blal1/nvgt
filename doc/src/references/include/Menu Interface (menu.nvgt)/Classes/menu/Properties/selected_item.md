# selected_item
The index of the item that the user has chosen, starting from 0.

`int menu::selected_item;`

## Remarks:
This is -1 while the menu is running and if the user has left it with escape. The property is read only. It is only meaningful once `monitor()` or `run()` has been called, before that it is 0.
