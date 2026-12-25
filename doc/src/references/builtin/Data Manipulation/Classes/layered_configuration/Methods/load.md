# load
Add the settings of a file.

`bool layered_configuration::load(const string&in filename, const string&in format = "", configuration_layer layer = CONFIGURATION_SETTINGS);`

## Arguments:
* const string&in filename: the file to read.
* const string&in format = "": "ini", "properties", "json" or "xml". If this is empty, it is the extension of the file.
* configuration_layer layer = CONFIGURATION_SETTINGS: the layer to use.

## Returns:
bool: true if the file was read, or false if it can't be opened, for example because it doesn't exist yet.

## Remarks:
Settings that the layer already has remain unless the file contains them too, so several files can be loaded one after the other.

An exception is thrown if the contents aren't valid or the format is unknown. In that case nothing has changed. Use try and catch if players can edit the file.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
