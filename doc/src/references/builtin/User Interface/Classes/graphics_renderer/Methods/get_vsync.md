# get_vsync
Get the current vsync setting.

`bool get_vsync(int&out vsync) const;`

## Arguments:
* int&out vsync: receives the vsync mode (0 = disabled, 1 = enabled, -1 = adaptive).

## Returns:
bool: true on success, false on failure.
