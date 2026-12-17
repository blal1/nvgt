# present
Display the rendered content on screen.

`bool present();`

## Returns:
bool: true on success, false on failure.

## Remarks:
This method copies the rendering target to the screen, making all draw operations since the last `clear()` visible. Call this at the end of each frame after drawing is complete.
