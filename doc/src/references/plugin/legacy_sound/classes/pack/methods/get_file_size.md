# get_file_size
Returns the size of a particular file in the pack.

`uint pack::get_file_size(const string&in filename);`

## Arguments:
* const string&in filename: the name of the file to query the size of.

## Returns:
uint: the size of the file (in bytes), or 0 if no file with that name was found.

## Remarks:
If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
