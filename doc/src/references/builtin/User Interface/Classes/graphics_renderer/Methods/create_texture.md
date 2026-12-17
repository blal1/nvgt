# create_texture
Create a texture from a graphic for efficient repeated rendering.

`graphics_texture@ create_texture(graphic@ gfx);`

## Arguments:
* graphic@ gfx: the graphic to convert.

## Returns:
graphics_texture@: the texture, or null on failure.

## Remarks:
Textures are stored in GPU memory and are much faster to draw repeatedly than graphics. Create a texture once and reuse it with `render_texture()`.
