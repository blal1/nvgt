# set_color_scale
Set a multiplier for color values.

`bool set_color_scale(float scale);`

## Arguments:
* float scale: the color scale factor.

## Returns:
bool: true on success, false on failure.

## Remarks:
This multiplies the RGB components of textures when rendering. A scale of 1.0 is normal; higher values brighten colors, lower values darken them.
