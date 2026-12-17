# MOUSE_ABSOLUTE_Z
The total distance the mouse wheel has scrolled since the program started.

`const float MOUSE_ABSOLUTE_Z;`

## Remarks:
See MOUSE_ABSOLUTE_X, MOUSE_ABSOLUTE_Y and MOUSE_ABSOLUTE_Z for complete documentation.

MOUSE_ABSOLUTE_Z starts at 0 and accumulates every scroll of the mouse wheel. Unlike MOUSE_Z (which shows movement since the last `mouse_update()` call), this is a running total. It is updated automatically without needing to call `mouse_update()`.
