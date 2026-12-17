# graphics_texture
A texture stored in GPU memory for fast rendering.

## Remarks:
The graphics_texture class holds an image in GPU memory for efficient repeated drawing. Textures cannot be created directly; use `graphics_renderer::create_texture()` to convert a graphic into a texture.

Textures are much faster to draw than graphics, especially when drawing the same image many times per frame. They support color and alpha modulation to tint or fade the image, and blend modes for transparency effects.

A texture is tied to the renderer that created it and becomes invalid if that renderer is destroyed.
