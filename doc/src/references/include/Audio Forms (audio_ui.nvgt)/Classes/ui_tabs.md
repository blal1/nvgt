# ui_tabs and ui_page
A row of tabs, each with a page of controls. Only the controls of the chosen page exist for the user.

1. `ui_tabs(const string&in label = "");`
2. `ui_page(const string&in label = "");`

You don't create pages yourself. `add_page` does it.

## Properties of ui_tabs:
* `int index`: the chosen page, or -1 if there is none. Values outside of the pages are ignored.
* `int count` (read-only): the number of pages.
* `ui_page@ page` (read-only): the chosen page, or null.
* `bool wrap = false`: whether the arrow keys go from the last page to the first and back.

## Methods of ui_tabs:
* `ui_page@ add_page(const string&in label);`
* `bool remove_page(int index);`
* `ui_page@ get_page(int index);` Returns null if there is no such page.
* `int index_of(const ui_control@ page);`
* `bool choose(int index);` Changes the page as the user does: the tabs receive the focus and `on_change` is called.
* `bool move(int direction, bool around = false);` Chooses the next page, or the previous one if the direction is -1.

A `ui_page` is a `ui_group`, and has the same methods to add controls.

## Keys:
* Left and right, up and down: go to the previous or next page.
* Home and end: go to the first or last page.
* Control+tab and control+shift+tab, control+page down and control+page up: the same from anywhere on the page.
* The shortcut of a page chooses it.

## Remarks:
Pages that are disabled or hidden are passed over. The label of the tabs is often unnecessary, since the names of the pages are spoken.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Settings");
	ui_form f("Settings");
	ui_tabs@ tabs = f.add_tabs();
	ui_page@ audio = tabs.add_page("&Audio");
	audio.add_slider("&Volume");
	ui_page@ game = tabs.add_page("&Game");
	game.add_list("&Difficulty", {"Easy", "Hard"});
	f.add_button("OK", ui_button_default);
	f.run();
}
```
