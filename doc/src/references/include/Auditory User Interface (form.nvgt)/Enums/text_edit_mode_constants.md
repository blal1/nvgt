# text_edit_mode_constants
These constants are used with `audio_form::edit_text` and choose what happens to the text after the position being edited.

* edit_mode_replace: everything from the position on is removed, then the new text is added.
* edit_mode_trim_to_length: the new text covers the old one, and stops at the end of it if it's longer. This is the default.
* edit_mode_append_to_end: the new text covers the old one, and continues beyond the end of it if it's longer.
