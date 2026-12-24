# focused_item
The index of the item that the user is on, starting from 0, or -1 if there is none.

`int menu::focused_item;`

## Remarks:
Assigning a value moves the cursor without speaking. `set_focused_item` can speak the item as well.

Don't confuse this with `selected_item`, which is the item that the user has chosen with enter.
