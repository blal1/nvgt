# set_speech_verbosity_options
Sets the wording of some messages of a control, as well as its keyboard echo.

`bool audio_form::set_speech_verbosity_options(int control_index, string highlight_selection, string highlight_unselection, string deletion, string percentage, int keyboard_echo);`

## Arguments:
* int control_index: the index of the control.
* string highlight_selection: spoken after text that the user selects. The default is `"Selected"`.
* string highlight_unselection: spoken after text that the user unselects. The default is `"Unselected"`.
* string deletion: spoken after a character that the user deletes. It's empty by default.
* string percentage: spoken after the value of a progress bar. The default is `"Percent"`.
* int keyboard_echo: the keyboard echo mode (see `text_entry_speech_flags`).

## Returns:
bool: true on success, false on failure.

## Remarks:
All of the settings are replaced, so pass the defaults for those that you don't want to change.

To translate everything that forms say, set `tts_default_text_processing_callback` of speech.nvgt instead.
