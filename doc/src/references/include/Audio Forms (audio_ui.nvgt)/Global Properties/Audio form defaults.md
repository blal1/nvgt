# Audio form defaults
Global properties that apply to all forms of audio_ui.nvgt.

* `ui_speaker@ ui_default_speaker = null`: what forms speak through if their `speaker` is null. If this is null as well, the `speak` function of speech.nvgt is used.
* `ui_input@ ui_default_input = null`: where forms get their input if their `input` is null. If this is null as well, it is the keyboard.
* `ui_echo_mode ui_default_echo = ui_echo_characters`: the `echo` of text fields that are created from then on.
* `dictionary ui_symbols`: the names that are spoken for single characters such as punctuation marks. The names are translated like all other texts. Change it to name further characters.
