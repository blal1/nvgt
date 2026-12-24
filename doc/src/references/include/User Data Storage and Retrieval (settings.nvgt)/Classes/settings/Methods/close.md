# close
Save the settings and empty the object.

`bool settings::close(bool save_data = true);`

## Arguments:
* bool save_data = true: whether the data should be saved first. Values that were saved before remain in the file even if this is false.

## Returns:
bool: true on success, false if the object isn't active or the file could not be saved.

## Remarks:
Don't use the object after this until you have called `setup()` again. The `active` property is still true, but all values are gone from memory, so writing one would replace the file with one that contains nothing else.

If `instant_save` is true, there is no need to call this, as everything is saved already.
