# audioform_errorcodes
This enum contains any error values that can be returned by the `audio_form::get_last_error();` function.

* form_error_none: No error.
* form_error_invalid_index: there is no control with this index. In `add_text`, the position is beyond the end of the text.
* form_error_invalid_control: the control has been deleted, or it's of a type that doesn't support the operation. Some methods also use this in place of `form_error_invalid_index`.
* form_error_invalid_value: you provided an invalid value, such as a progress above 100.
* form_error_invalid_operation: the operation isn't possible at the moment, such as pausing a progress timer that isn't running.
* form_error_no_window: `create_window` hasn't been called.
* form_error_window_full: the form has reached its maximum number of controls.
* form_error_text_too_long: the text provided is longer than the maximum length of the input box.
* form_error_list_empty: the list has no items.
* form_error_list_full: the list has reached its maximum number of items.
* form_error_invalid_list_index: the list has no item at that index.
* form_error_control_invisible: the control can't be focused because it's hidden.
* form_error_no_controls_visible: no controls are currently visible.
