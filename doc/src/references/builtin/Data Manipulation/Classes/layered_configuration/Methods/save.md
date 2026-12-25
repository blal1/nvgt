# save
Write the settings to a file.

`bool layered_configuration::save(const string&in filename, const string&in format = "") const;`

## Arguments:
* const string&in filename: the file to write.
* const string&in format = "": "ini", "properties", "json" or "xml". If this is empty, it is the extension of the file.

## Returns:
bool: true if the file was written.

## Remarks:
Only the layer CONFIGURATION_SETTINGS is saved, without defaults and overrides.

The data is first written to a file with .tmp at the end of its name, which then replaces the old one. If something goes wrong, the old file is still there.

An exception is thrown if the format is unknown, or can't contain one of the settings. See to_string.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
