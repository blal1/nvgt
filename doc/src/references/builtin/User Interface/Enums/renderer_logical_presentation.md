# renderer_logical_presentation
How a logical resolution maps to the actual rendering output.

* LOGICAL_PRESENTATION_DISABLED: logical presentation is disabled; rendering uses actual pixels.
* LOGICAL_PRESENTATION_STRETCH: the logical area is stretched to fill the output, possibly distorting the aspect ratio.
* LOGICAL_PRESENTATION_LETTERBOX: the logical area is scaled uniformly to fit, with letterboxing if the aspect ratios differ.
* LOGICAL_PRESENTATION_OVERSCAN: the logical area is scaled uniformly to fill, cropping if the aspect ratios differ.
* LOGICAL_PRESENTATION_INTEGER_SCALE: the logical area is scaled by integer factors only, for pixel-perfect rendering.

## Remarks:
Use these values with `graphics_renderer::set_logical_presentation()` to enable resolution-independent rendering. Logical presentation lets you draw at a fixed virtual resolution and have it scaled to whatever size the window actually is.
