# dump
Save the data to the file.

`bool settings::dump();`

## Returns:
bool: true on success, false on failure.

## Remarks:
You need this if `instant_save` is false, and after you call `remove_value()`, which never saves the file itself. The `close()` method saves as well by default.
