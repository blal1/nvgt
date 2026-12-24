# add_item_tts
Adds an item that is spoken.

`int dynamic_menu::add_item_tts(string text, string name = "");`

## Arguments:
* string text: the text to speak when the user moves to this item.
* string name = "": a name that identifies the item. The user never hears it.

## Returns:
int: the position of the new item, starting from 1, or -1 if the menu is running.

## Remarks:
Names are useful when the items of a menu vary, for example when "Continue" only exists if there is a saved game. The number of the other items then changes, but not their name. See `get_item_name`.
