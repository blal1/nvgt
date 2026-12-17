# get_current_output_size
Get the current output size, accounting for scaling and high-DPI.

`bool get_current_output_size(int&out w, int&out h) const;`

## Arguments:
* int&out w: receives the current width.
* int&out h: receives the current height.

## Returns:
bool: true on success, false on failure.

## Remarks:
This returns the output size adjusted for any display scaling or high-DPI settings.
