# delete_item
Removes an item from the menu.

`bool menu::delete_item(int index, bool reset_cursor = true);`

## Arguments:
* int index: the index of the item to remove, starting from 0.
* bool reset_cursor = true: if this is true, no item is focused afterwards, and the user must press down arrow, home or end again. If it's false and the cursor was on this item or after it, it moves to the previous item.

## Returns:
bool: true if the item was removed, false if it doesn't exist.

## Remarks:
Nothing is spoken.
