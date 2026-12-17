# set_alpha_mod
Set an alpha multiplier for the texture.

`bool set_alpha_mod(uint alpha);`

## Arguments:
* uint alpha: the alpha multiplier (0-255), where 255 is fully opaque and 0 is invisible.

## Returns:
bool: true on success, false on failure.

## Remarks:
This affects the overall transparency of the texture when drawn. It is multiplied with any per-pixel alpha the texture already has.
