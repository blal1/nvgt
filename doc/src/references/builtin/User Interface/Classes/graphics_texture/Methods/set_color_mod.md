# set_color_mod
Set a color to multiply with the texture when rendering.

`bool set_color_mod(uint r, uint g, uint b);`

## Arguments:
* uint r: the red multiplier (0-255).
* uint g: the green multiplier (0-255).
* uint b: the blue multiplier (0-255).

## Returns:
bool: true on success, false on failure.

## Remarks:
This tints the texture when it is drawn. Each pixel's color is multiplied by these values (divided by 255). Setting all to 255 produces the original colors; lower values darken or shift the color.
