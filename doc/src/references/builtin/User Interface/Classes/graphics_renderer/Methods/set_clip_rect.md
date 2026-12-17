# set_clip_rect
Set a clipping rectangle that restricts where drawing appears.

`bool set_clip_rect(int x, int y, int w, int h);`

## Arguments:
* int x: the x coordinate of the clipping rectangle.
* int y: the y coordinate of the clipping rectangle.
* int w: the width of the clipping rectangle.
* int h: the height of the clipping rectangle.

## Returns:
bool: true on success, false on failure.

## Remarks:
Anything drawn outside the clipping rectangle will not appear. This is useful for creating scroll areas or other constrained drawing regions.
