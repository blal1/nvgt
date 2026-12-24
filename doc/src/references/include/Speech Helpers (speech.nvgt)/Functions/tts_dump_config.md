# tts_dump_config
Turn the settings of a voice into a string that you can save.

`string tts_dump_config(tts_voice@ v, bool save_screen_reader_setting = false);`

## Arguments:
* tts_voice@ v: the voice object.
* bool save_screen_reader_setting = false: whether to include the global `use_sr` property.

## Returns:
string: the settings, which `tts_load_config()` can read.

## Remarks:
The string contains the name of the voice, the rate, a 0 that is reserved, the volume, and 1 or 0 for `use_sr` if it is included. The parts are separated by "||", for example "Microsoft Zira Desktop||2||0||-10||1". If no voice is selected, the name is "default". The pitch is not included.

See `tts_config()` for an example that saves the settings to a file.
