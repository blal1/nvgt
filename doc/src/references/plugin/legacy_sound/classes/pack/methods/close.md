# close
Closes a pack, freeing all its resources.

`bool pack::close();`

## Returns:
bool: true if the pack was successfully closed, false otherwise.

## Remarks:
The number of files in the pack is only written to it by this method. A pack that you have created or appended to is incomplete until it is closed, which also happens when the last handle to the object is released.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
