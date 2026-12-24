# close
Save the settings and empty the object.

`bool settings::close(bool save_data = true);`

## Arguments:
* bool save_data = true: whether the data should be saved first. Values that were saved before remain in the file even if this is false.

## Returns:
bool: true on success, false if the object isn't active or the file could not be saved.

## Remarks:
After this, `active` is false, reading gives the default values and writing returns false, until you call `setup()` again. If saving fails, the object stays active and keeps its values.

If `instant_save` is true, there is no need to call this, as everything is saved already.
