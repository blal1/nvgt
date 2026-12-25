# Moving from form.nvgt
form.nvgt isn't going away, and you don't need to change a script that works. Both includes can be used in the same script, so you can also replace one form after the other.

## The main differences
* A control is an object and not a number. Its settings are properties, and there are no error codes to check.
* There is no `create_window`. The title is passed to the constructor, and a form opens with `run`, `open` or the first `update`. A window is never shown for you.
* There is no limit of 50 controls.
* Tab passes over disabled controls, as in Windows. Set `skip_disabled` to false to reach them.
* The shortcut of a button presses it and the shortcut of a check box changes it, as in Windows.
* Entering a text field with one line selects its text, as in Windows, so that typing replaces it. Set `select_on_focus` to false to turn this off.
* Home goes to the minimum of a slider and end to the maximum. In form.nvgt it is the other way around.
* The delete key speaks the character that is now at the cursor, not the deleted one.
* Lengths and positions are counted in characters instead of bytes, and lines and columns from 1. Lines in a text field are separated by `\n` and not by `\r\n`.
* What the script changes is never spoken by itself, except for labels with `live` set to true and progress bars. There are no parameters that ask for speech.

## Forms
* `create_window(title)`: `ui_form f(title);`
* `monitor()`: `f.update()`, which returns false when the form is closed.
* `focus(c)`: `c.focus()`
* `focus_silently(c)`: `f.set_focus(c, true)`
* `get_current_focus()`: `f.focused_control`
* `delete_control(c)`: `f.remove(c)`
* `reset()`: `f.clear()`, or create a new form.
* `create_subform`: `f.add_group(label)`, and add the controls to the group. A form can't be a control of another one, but can be opened on top of it with `show_dialog`.
* `set_default_keyboard_echo`: `ui_default_echo` for all fields created from then on.
* `background_callback` and utility forms: call your own function before `update`, and use `show_dialog`.

## All controls
* `get_caption`, `set_caption`: `c.label`
* `set_state(c, enabled, visible)`, `is_enabled`, `is_visible`: `c.enabled` and `c.visible`
* `set_custom_type`, `get_custom_type`: `c.role`
* `get_control_type`: `cast<ui_list>(c) !is null`, and so on.
* `set_event_callback` and `event_callback`: `c.on_focus`, `c.on_blur`, `c.on_change` and `c.on_activate`. They are called after the event and return nothing.

## Buttons and links
* `create_button(caption, primary, cancel)`: `f.add_button(label, ui_button_default)` or `f.add_button(label, ui_button_cancel)`
* `is_pressed(c)`: `c.was_activated()`, or compare the return value of `f.run()`.
* `set_button_attributes`, `set_default_controls`: `c.is_default` and `c.is_cancel`. Remember that `closes` decides whether the form closes.
* `get_default_button`, `get_cancel_button`: methods of the form with the same names.
* `create_link`: `f.add_button(label)` with the `role` "Link", and `urlopen` in `on_activate`.

## Check boxes
* `create_checkbox(caption, checked, read_only)`: `f.add_checkbox(label, checked)` and `c.read_only`
* `is_checked`, `set_checkbox_mark`: `c.checked`

## Text fields
* `create_input_box(caption, text, mask, maximum_length, read_only, multiline, multiline_enter)`: `f.add_text_field(label, text, flags)` with the flags `ui_password`, `ui_read_only` and `ui_multiline`, and the properties `max_length` and `enter_inserts_line`
* `get_text`, `set_text`: `c.text`
* `add_text`, `edit_text`: `c.insert(text)` at the cursor, or `c.text += text`
* `get_text_cursor`: `c.cursor`
* `get_line_number`, `get_line_column`, `set_line`: `c.line`, `c.column` and `c.move_to(line, column)`
* `select_text`: `c.select(start, end)`, where the end isn't included.
* `search`: `c.find(text, direction)`
* `set_disallowed_chars`: `c.disallowed_characters` or `c.allowed_characters`
* `set_keyboard_echo`: `c.echo`
* `set_enable_search`: `c.searchable`

## Lists and tab panels
* `create_list(caption, maximum_items, multiselect, repeat_boundary_items)`: `f.add_list(label)` with the properties `checkable` and `repeat_at_edge`. What form.nvgt calls multiselect is `checkable`. The property `multiselect` lets the user select several items with shift and control instead.
* `add_list_item`: `c.add_item(text, id, checked, position)`
* `delete_list_item`, `clear_list`: `c.remove_item(index)` and `c.clear()`
* `edit_list_item`, `get_list_item`, `get_list_item_id`: `c.get_item(index).text` and `c.get_item(index).id`
* `get_list_position`, `set_list_position`: `c.index`
* `get_list_count`: `c.count`
* `get_list_index_by_id`: `c.find_id(id)`
* `get_checked_list_items`: `c.get_checked_items()`
* `create_tab_panel`: `f.add_tabs()`. The controls of each page belong to it, so you don't have to hide and show them.

## Sliders, progress bars and status bars
* `create_slider(caption, value, minimum, maximum, text, step)`: `f.add_slider(label, value, minimum, maximum, step)` and `c.suffix`
* `get_slider`, `set_slider`: `c.value`, `c.minimum`, `c.maximum` and `c.step`
* `set_slider_text_value`: `c.formatter`
* `create_progress_bar`, `set_progress`: `f.add_progress(label)` and `c.value`. It speaks each time a multiple of `announce_every` is passed, and not at intervals.
* `create_status_bar`: `f.add_label(label, text)`, with `live` set to true if changes should be spoken.
* `create_keyboard_area`: derive a class from `ui_control` and override `handle_key`.

## Menus, input forms and dialogs
menu.nvgt, input_forms.nvgt, virtual_dialogs.nvgt and the settings dialog of speech.nvgt are based on form.nvgt and will stay so, because scripts use the `audio_form` in `menu.form`, `input_form.main_form` and `tts_config_form`, and `audioform_default_background_callback` applies to all of them. They can be used in the same script as audio_ui.nvgt. If you want its controls there as well, a form with a few of them does the same:

* `menu`: a form with a list. Use the properties `wrap` and `repeat_at_edge` of the list, `on_change` in place of `item_selected_callback`, and `on_sound` of the form for the sounds.
* `yes_no`, `virtual_question` and `virtual_message_box`: a form with a label for the text and a button for each answer. Compare the return value of `run`.
* `virtual_input_box` and `virtual_info_box`: a form with a text field, which has the flags `ui_read_only` and `ui_multiline` for a text to read.
* `input_form`: a form with a control for each field. Set `closes` of the OK button to false and call `close` in its `on_activate` once all fields are right.

This is a menu that asks before the program ends:
```NVGT
#include "audio_ui.nvgt"

string choose(const string&in title, const string[]@ items) {
	ui_form f(title);
	ui_list@ choices = f.add_list("", items);
	choices.wrap = true;
	ui_button@ ok = f.add_button("OK", ui_button_default);
	f.add_button("Cancel", ui_button_cancel);
	return @f.run() == @ok ? choices.text : "";
}
bool confirm(const string&in question) {
	ui_form f(question);
	ui_button@ yes = f.add_button("&Yes");
	f.add_button("&No", ui_button_cancel);
	return @f.run() == @yes;
}
void main() {
	show_window("Example game");
	while (true) {
		string choice = choose("Main menu", {"Start", "Exit"});
		if (choice == "Start") alert("Example game", "The game would start now.");
		else if (confirm("Do you really want to exit?")) return;
	}
}
```

## Not available
* The dialog of control+g, which goes to a line or item by its number. Use `move_to` or `index` with a form of your own.
* The overwrite mode, and changing the keyboard echo with f2.
* `set_enable_delete` and `set_clipboard_flags`. Derive a class from `ui_text_field` and override `handle_key` to refuse these keys.
* `set_output_mode` and `set_tts_object`, which have no effect in form.nvgt either. Set the `speaker` of the form instead.
