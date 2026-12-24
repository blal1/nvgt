# close
Save the settings and stop using the file.

`bool settings::close(bool save_data = true);`

## Arguments:
* bool save_data = true: whether the data should be saved first. Values that were saved before remain in the file even if this is false.

## Returns:
bool: true on success, false if the object isn't active or the file could not be saved.

## Remarks:
The object isn't active after this. Writing a value fails, and reading one gives the default value, until you call `setup()` again.

If `instant_save` is true, there is no need to call this, as everything is saved already.
