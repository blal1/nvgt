# renderer
The renderer the window draws with, which gives lower level access to drawing.

`graphics_renderer@ game_window::renderer;`

## Remarks:
This property is read only, but the methods of the renderer can be called to draw. It is null if the renderer couldn't be created. See the graphics_renderer class for an example.
