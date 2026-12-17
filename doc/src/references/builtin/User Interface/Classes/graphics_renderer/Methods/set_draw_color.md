# set_draw_color
Set the color used for drawing operations.

`bool set_draw_color(uint r, uint g, uint b, uint a);`

## Arguments:
* uint r: the red component (0-255).
* uint g: the green component (0-255).
* uint b: the blue component (0-255).
* uint a: the alpha component (0-255), where 255 is fully opaque.

## Returns:
bool: true on success, false on failure.

## Remarks:
This color is used by `clear()`, `draw_point()`, `draw_line()`, `draw_rect()`, and `fill_rect()`.
