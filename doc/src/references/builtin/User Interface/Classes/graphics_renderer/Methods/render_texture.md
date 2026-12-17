# render_texture
Draw a texture at a position.

1. `bool render_texture(graphics_texture@ tex, float dst_x, float dst_y);`
2. `bool render_texture(graphics_texture@ tex, float src_x, float src_y, float src_w, float src_h, float dst_x, float dst_y, float dst_w, float dst_h);`

## Arguments:
* graphics_texture@ tex: the texture to draw.
* float dst_x: the destination x coordinate.
* float dst_y: the destination y coordinate.
* float src_x, src_y, src_w, src_h (2): the source rectangle within the texture.
* float dst_w, dst_h (2): the destination size (for scaling).

## Returns:
bool: true on success, false on failure.

## Remarks:
The first form draws the entire texture at its natural size. The second form draws a portion of the texture and can scale it.
