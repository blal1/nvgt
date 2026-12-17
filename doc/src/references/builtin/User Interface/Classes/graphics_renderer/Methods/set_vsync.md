# set_vsync
Enable or disable vertical sync.

`bool set_vsync(int vsync);`

## Arguments:
* int vsync: 0 for immediate updates, 1 for vsync, -1 for adaptive vsync (if available).

## Returns:
bool: true on success, false on failure.

## Remarks:
Vsync synchronizes frame updates with the display's refresh rate, preventing screen tearing but potentially limiting frame rate.
