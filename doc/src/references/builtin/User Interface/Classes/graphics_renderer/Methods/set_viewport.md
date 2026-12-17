# set_viewport
Set the drawing area within the rendering target.

`bool set_viewport(int x, int y, int w, int h);`

## Arguments:
* int x: the x coordinate of the viewport.
* int y: the y coordinate of the viewport.
* int w: the width of the viewport.
* int h: the height of the viewport.

## Returns:
bool: true on success, false on failure.

## Remarks:
The viewport defines which portion of the rendering target is used for drawing. Coordinates outside the viewport are clipped.
