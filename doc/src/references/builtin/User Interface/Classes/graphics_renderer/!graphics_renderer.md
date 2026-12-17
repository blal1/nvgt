# graphics_renderer
A renderer draws graphics into a window using hardware acceleration.

`graphics_renderer();`

## Remarks:
The graphics_renderer class provides GPU-accelerated 2D rendering. It is created by calling the constructor, which attaches to the currently focused window, or use `game_window.renderer` to get the renderer associated with a specific window.

A renderer draws primitives (points, lines, rectangles) and textures onto its window. Drawing operations modify an offscreen buffer; call `present()` to show the result. Call `clear()` to erase the buffer before each frame.

For best performance, convert graphics to textures with `create_texture()` and reuse them. Drawing a graphic directly with `render_graphic()` creates a temporary texture each time, which is slower.

The renderer supports scaling, viewports, clipping, logical presentation modes (for resolution-independent rendering), and blend modes for alpha transparency and other effects.

## Example:
```NVGT
void main() {
	show_window("Renderer Example", 640, 480);
	graphics_renderer renderer;
	if (!renderer.is_valid) {
		alert("Error", "Could not create renderer.");
		return;
	}
	// Main loop
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		renderer.clear();
		renderer.set_draw_color(255, 0, 0, 255); // Red
		renderer.fill_rect(100, 100, 50, 50);
		renderer.set_draw_color(0, 255, 0, 255); // Green
		renderer.draw_line(0, 0, 639, 479);
		renderer.present();
	}
}
```
