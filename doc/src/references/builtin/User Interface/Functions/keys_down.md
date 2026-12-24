# keys_down
Returns a handle to an array of keys that are held down.

`uint[]@ keys_down();`

## Returns:
uint[]@: a handle to an array containing keys that are held down.

## Remarks:
This array contains exactly the keys for which `key_down()` returns true, so a key that was forced up with `insure_key_up()` is not included.

For a complete list of keys that can be returned by this function, see input constants.
