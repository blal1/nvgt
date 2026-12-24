# render_texture_rotated
Draw a texture with rotation and optional flipping.

1. `bool render_texture_rotated(graphics_texture@ tex, float dst_x, float dst_y, double angle, flip_mode flip = FLIP_NONE);`
2. `bool render_texture_rotated(graphics_texture@ tex, float src_x, float src_y, float src_w, float src_h, float dst_x, float dst_y, float dst_w, float dst_h, double angle, float center_x, float center_y, flip_mode flip = FLIP_NONE);`

## Arguments:
* graphics_texture@ tex: the texture to draw.
* float dst_x, dst_y: the destination position.
* double angle: the rotation angle in degrees.
* flip_mode flip = FLIP_NONE: optional flipping (horizontal, vertical, or none).
* float src_x, src_y, src_w, src_h (2): the source rectangle within the texture.
* float dst_w, dst_h (2): the destination size.
* float center_x, center_y (2): the rotation center point, relative to the destination rectangle's top-left.

## Returns:
bool: true on success, false on failure.

## Remarks:
The first form rotates around the center of the destination rectangle. The second form allows specifying a custom rotation point.
