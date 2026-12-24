# load_string
This function loads INI data stored as a string, doing it this way insures that ini data can come from any source, such as an encrypted string if need be.

`bool ini::load_string(string data, const string&in filename = "*");`

## Arguments:
* string data: the INI data to load (as a string).
* const string&in filename = "*": the text to store in the `loaded_filename` property.

## Returns:
bool: true if the data was successfully loaded, false otherwise.

## Remarks:
Input data must have CRLF line endings. Text with only line feeds is taken as one single line, and loaded wrongly without an error.
