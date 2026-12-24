# get_item_index
Finds an item from its ID.

`int menu::get_item_index(const string&in id);`

## Arguments:
* const string&in id: the ID to look for.

## Returns:
int: the index of the first item with this ID, or -1 if there is none.

## Remarks:
This goes through the items one by one, so avoid calling it all the time in a menu with thousands of items.
