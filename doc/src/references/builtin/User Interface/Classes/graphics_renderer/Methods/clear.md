# clear
Clear the rendering target with the current draw color.

`bool clear();`

## Returns:
bool: true on success, false on failure.

## Remarks:
This method fills the entire rendering target with the current draw color, erasing all previous content. Call this at the start of each frame before drawing.
