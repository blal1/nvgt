# tts_config_form
The dialog that `tts_config()` has open, or null if there is none. It is only set when the main_config argument of that function is true.

`audio_form@ tts_config_form;`

## Remarks:
`raw_speak()` uses this to read the selected settings from the dialog. You should not change it.
