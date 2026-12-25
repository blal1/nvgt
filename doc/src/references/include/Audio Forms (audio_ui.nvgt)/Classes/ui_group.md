# ui_group
Controls that belong together. When the focus enters a group, its label is spoken before the control.

`ui_group(const string&in label = "");`

## Properties:
* `int control_count` (read-only): how many controls and groups are directly in this one.

## Methods that add a new control and return it:
* `ui_button@ add_button(const string&in label, ui_button_type type = ui_button_normal);`
* `ui_checkbox@ add_checkbox(const string&in label, bool checked = false);`
* `ui_text_field@ add_text_field(const string&in label, const string&in text = "", int flags = 0);`
* `ui_list@ add_list(const string&in label, const string[]@ items = null);`
* `ui_slider@ add_slider(const string&in label, double value = 50, double minimum = 0, double maximum = 100, double step = 1);`
* `ui_progress@ add_progress(const string&in label, double value = 0);`
* `ui_label@ add_label(const string&in label, const string&in text = "");`
* `ui_group@ add_group(const string&in label);`
* `ui_tabs@ add_tabs(const string&in label = "");`

The arguments are explained on the pages of these classes.

## Other methods:
* `bool add(ui_control@ control, int position = -1);` Adds a control that you have created, at the end or before the one at the given position. Returns false if it is null, a form, or already in another group.
* `bool remove(ui_control@ control);` Returns false if the control isn't directly in this group.
* `void clear();` Removes everything.
* `ui_control@ get_control(int index);` Returns null if there is no such control.
* `int index_of(const ui_control@ control);` Returns -1 if the control isn't directly in this group.

## Remarks:
The order in the group is the order of the tab key. Groups can contain other groups.

If a group is disabled or hidden, this applies to everything in it, and the properties of the controls keep their values. The shortcut of a group moves to its first control.

A group without a label isn't spoken. It is useful for hiding or removing several controls at once.

## Example:
```NVGT
#include "audio_ui.nvgt"

ui_group@ server;
void online_changed(ui_control@ control) { server.enabled = cast<ui_checkbox>(control).checked; }

void main() {
	show_window("Game");
	ui_form f("New game");
	ui_checkbox@ online = f.add_checkbox("Play &online");
	@online.on_change = online_changed;
	@server = f.add_group("Server");
	server.add_text_field("&Address", "example.com");
	server.add_text_field("&Port", "10000").allowed_characters = "0123456789";
	server.enabled = false;
	f.add_button("Start", ui_button_default);
	f.add_button("Cancel", ui_button_cancel);
	f.run();
}
```
