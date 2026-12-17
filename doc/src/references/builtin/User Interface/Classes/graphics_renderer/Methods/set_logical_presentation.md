# set_logical_presentation
Set a logical resolution for resolution-independent rendering.

`bool set_logical_presentation(int w, int h, renderer_logical_presentation mode);`

## Arguments:
* int w: the logical width.
* int h: the logical height.
* renderer_logical_presentation mode: how to map logical coordinates to the output.

## Returns:
bool: true on success, false on failure.

## Remarks:
Logical presentation lets you draw at a fixed virtual resolution regardless of the actual window size. The mode controls how the logical area maps to the window: stretching to fill, letterboxing to preserve aspect ratio, overscanning to fill without letterbox, or integer scaling for pixel-perfect rendering.
