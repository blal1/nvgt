# graphics_renderer
A renderer draws graphics into a window using hardware acceleration.

`graphics_renderer();`

## Remarks:
The graphics_renderer class provides GPU-accelerated 2D rendering. Every window that NVGT creates already has a renderer, which you get with the `renderer` property of the window. The constructor instead tries to create a new renderer for the window that has the keyboard focus. As a window can only have one renderer, this doesn't work for NVGT's own windows, so scripts normally don't use it.

A renderer draws primitives (points, lines, rectangles) and textures onto its window. Drawing operations modify an offscreen buffer; call `present()` to show the result. For the main window, `wait()` and `refresh_window()` do this automatically when something was drawn. Set a color with `set_draw_color()` and call `clear()` to erase the buffer before each frame.

A renderer and its textures stop working when the window is destroyed. Handles to them stay safe to use, but their methods do nothing and return false.

For simple drawing, the methods of the game_window class are more convenient, and they can draw text as well.

For best performance, convert graphics to textures with `create_texture()` and reuse them. Drawing a graphic directly with `render_graphic()` creates a temporary texture each time, which is slower.

The renderer supports scaling, viewports, clipping, logical presentation modes (for resolution-independent rendering), and blend modes for alpha transparency and other effects.

## Example:
```NVGT
void main() {
	game_window@ win = show_window("Renderer Example");
	graphics_renderer@ renderer = win.renderer;
	if (@renderer == null || !renderer.is_valid) {
		alert("Error", "Could not create renderer.");
		return;
	}
	// Main loop
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		renderer.set_draw_color(0, 0, 0, 255); // Black
		renderer.clear();
		renderer.set_draw_color(255, 0, 0, 255); // Red
		renderer.fill_rect(100, 100, 50, 50);
		renderer.set_draw_color(0, 255, 0, 255); // Green
		renderer.draw_line(0, 0, 639, 639);
		// The next call to wait shows the result.
	}
}
```
