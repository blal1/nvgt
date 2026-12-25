# load_string
Add settings from a string.

`void layered_configuration::load_string(const string&in data, const string&in format, configuration_layer layer = CONFIGURATION_SETTINGS);`

## Arguments:
* const string&in data: the settings, in the same form as in a file.
* const string&in format: "ini", "properties", "json" or "xml".
* configuration_layer layer = CONFIGURATION_SETTINGS: the layer to use.

## Remarks:
This is useful for settings from a pack file, from a server or from an encrypted file. As with load, an exception is thrown if the data isn't valid, and then nothing has changed.
