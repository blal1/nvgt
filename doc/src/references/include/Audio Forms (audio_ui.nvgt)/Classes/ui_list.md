# ui_list
A list of items. One of them is focused, and optionally, items can be checked or several can be selected.

`ui_list(const string&in label = "", const string[]@ items = null);`

## Arguments:
* const string&in label = "": the name of the list.
* const string[]@ items = null: the texts of the first items.

## Properties:
* `int index`: the focused item, or -1 if there is none. The first item that is added is focused. Set it to -1 to let the user begin without a choice. Values that are too large give the last item.
* `int count` (read-only): the number of items.
* `ui_list_item@ item` (read-only): the focused item, or null.
* `string text`, `string id` (read-only): those of the focused item, or empty strings.
* `bool checkable = false`: whether the user can check and uncheck items with space.
* `bool multiselect = false`: whether the user can select several items.
* `bool wrap = false`: whether down goes from the last item to the first, and up from the first to the last.
* `bool repeat_at_edge = false`: whether the item is spoken again if the user tries to move beyond the end.
* `bool searchable = true`: whether control+f works.
* `int search_timeout = 1000`: after how many milliseconds without typing a new search by first letters begins.

## Methods:
* `int add_item(const string&in text, const string&in id = "", bool checked = false, int position = -1);` Adds an item at the end or at a position, and returns its index.
* `void add_items(const string[]@ texts);`
* `bool remove_item(int position);` If the focused item is removed, the next one is focused.
* `void clear();`
* `ui_list_item@ get_item(int index);` Returns null if there is no such item.
* `int find_id(const string&in id);` Returns the index of the item with this ID, or -1.
* `void check(int position, bool checked = true);`
* `int[]@ get_checked_items();` The indexes of the checked items.
* `int[]@ get_selected_items();` The indexes of the selected items. Without multiselect, this is the focused one.
* `void select_only(int position);` In a list with multiselect, selects this item and no other. The focus doesn't move.
* `bool find(const string&in text, int direction = 1);` Focuses the next item that contains the text, in upper or lower case. Returns false if there is no other.
* `string describe_item(int position);` What is spoken for an item. Override it to add something.
* `void speak_value();` Speaks the focused item, for example after you have removed one.

## ui_list_item
The items have the properties `string text`, `string id`, `bool checked`, `bool selected` and `var user_data`, which you can change at any time.

## Keys:
* Up and down: move by one item. Page up and page down: by 10. Home and end: to the first or last.
* Letters and digits: go to the next item that begins with what is typed. The same letter again goes to the next one.
* Space: check or uncheck, if `checkable` is true.
* With `multiselect`, shift and these keys extend the selection, control and these keys move without changing it, control+space selects or unselects one item, and control+a selects all. Without control and shift, moving selects only the new item.
* Enter: activates the list if `on_activate` is set, and otherwise presses the default button.

## Remarks:
`on_change` is called when the user moves to another item and when an item is checked or selected.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Backpack");
	ui_form f("Backpack");
	ui_list@ things = f.add_list("&Things");
	things.add_item("Rope", "rope");
	things.add_item("Lamp", "lamp", true);
	things.add_item("Bread", "bread");
	things.checkable = true;
	f.add_button("Take them", ui_button_default);
	f.run();
	string taken;
	int[]@ checked = things.get_checked_items();
	for (uint i = 0; i < checked.length(); i++) taken += things.get_item(checked[i]).text + "\n";
	alert("You take", taken);
}
```
