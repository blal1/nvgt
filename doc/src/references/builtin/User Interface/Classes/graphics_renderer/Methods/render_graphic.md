# render_graphic
Draw a graphic at a position.

1. `bool render_graphic(graphic@ gfx, float dst_x, float dst_y);`
2. `bool render_graphic(graphic@ gfx, float src_x, float src_y, float src_w, float src_h, float dst_x, float dst_y, float dst_w, float dst_h);`

## Arguments:
* graphic@ gfx: the graphic to draw.
* float dst_x: the destination x coordinate.
* float dst_y: the destination y coordinate.
* float src_x, src_y, src_w, src_h (2): the source rectangle within the graphic.
* float dst_w, dst_h (2): the destination size (for scaling).

## Returns:
bool: true on success, false on failure.

## Remarks:
The first form draws the entire graphic at its natural size. The second form draws a portion of the graphic and can scale it.

For better performance with repeated drawing, convert the graphic to a texture with `create_texture()` and use `render_texture()` instead.
