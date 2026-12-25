# audio_form
An audio form: a dialog made of controls that are operated with the keyboard and spoken to the user.

`audio_form();`

## Remarks:
For new scripts, the class `ui_form` of audio_ui.nvgt is recommended instead.

A new form is inactive. Call `create_window` before anything else, and `reset` if you want to empty the form and use it again.

In the documentation of the methods, `control_index` is always the number that was returned when the control was created. When a method can't do its work, it returns false if it returns a bool, -1 if it returns a number, and an empty string or array if it returns one of those. The reason is then available from `get_last_error`. The usual reasons are:
* `form_error_no_window`: `create_window` hasn't been called.
* `form_error_invalid_index`: there is no control with this index.
* `form_error_invalid_control`: the control has been deleted, or it's of a type that the method doesn't work on.

These are the methods by purpose:
* Form: `create_window`, `reset`, `monitor`, `check_shortcuts`, `get_last_error`.
* Creating and deleting controls: `create_button`, `create_checkbox`, `create_input_box`, `create_keyboard_area`, `create_link`, `create_list`, `create_progress_bar`, `create_slider`, `create_status_bar`, `create_subform`, `create_tab_panel`, `delete_control`.
* Focus: `focus`, `focus_interrupt`, `focus_silently`, `get_current_focus`.
* All controls: `get_caption`, `set_caption`, `get_control_type`, `get_control_attributes`, `get_control_count`, `set_custom_type`, `get_custom_type`, `has_custom_type`, `set_state`, `is_enabled`, `is_visible`, `set_event_callback`.
* Buttons: `is_pressed`, `set_button_attributes`, `set_default_controls`, `get_default_button`, `get_cancel_button`.
* Checkboxes: `is_checked`, `set_checkbox_mark`, `is_read_only`, `set_read_only`.
* Input boxes, content: `get_text`, `get_text_reference`, `set_text`, `add_text`, `edit_text`, `search`.
* Input boxes, cursor and selection: `get_text_cursor`, `get_line_number`, `get_line_column`, `set_line`, `select_text`.
* Input boxes, options: `set_read_only`, `is_read_only`, `is_multiline`, `get_password_mask`, `set_disallowed_chars`, `is_disallowed_char`, `set_clipboard_flags`, `set_enable_delete`, `set_delete_disabled_message`, `set_enable_go_to_index`, `set_enable_search`, `set_overwrite_mode`, `set_keyboard_echo`, `set_default_keyboard_echo`, `set_keyboard_echo_update_callback`, `set_speech_verbosity_options`.
* Lists and tab panels: `add_list_item`, `edit_list_item`, `edit_list_item_id`, `delete_list_item`, `delete_list_selections`, `clear_list`, `get_list_count`, `get_list_item`, `get_list_item_id`, `get_list_index_by_id`, `get_list_position`, `set_list_position`, `get_list_selections`, `get_checked_list_items`, `is_list_item_checked`, `set_list_properties`, `set_list_multinavigation`, `search`.
* Links: `get_link_url`, `set_link_url`.
* Progress bars: `get_progress`, `set_progress`, `activate_progress_timer`, `pause_progress_timer`.
* Sliders: `get_slider`, `set_slider`, `get_slider_minimum_value`, `get_slider_maximum_value`, `get_slider_step_size`, `set_slider_step_size`, `get_slider_text_value`, `set_slider_text_value`, `clear_slider_text_values`.
* Status bars: `get_text`, `set_text`, `add_text`, `edit_text`.
* Subforms: `set_subform`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Settings");
	audio_form f;
	f.create_window("Settings", false);
	int name = f.create_input_box("&Player name");
	int volume = f.create_slider("&Volume", 80, 0, 100);
	int sounds = f.create_checkbox("&Enable sounds", true);
	int ok = f.create_button("&OK", true);
	int cancel = f.create_button("Cancel", false, true);
	f.focus(name);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(ok)) {
			alert("Saved", "Name: " + f.get_text(name) + ", volume: " + f.get_slider(volume) + ", sounds: " + f.is_checked(sounds));
			break;
		}
		if (f.is_pressed(cancel)) break;
	}
}
```
