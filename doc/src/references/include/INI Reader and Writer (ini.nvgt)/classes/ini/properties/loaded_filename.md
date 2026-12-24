# loaded_filename
Contains the filename of the currently loaded INI data.

`string ini::loaded_filename;`

## Remarks:
This is empty if nothing was loaded, or `*` if the data was loaded with `load_string()` and no name was given.
