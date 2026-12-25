# set_color_mod
Set a color that is multiplied with the image when it is drawn.

`bool graphic::set_color_mod(uint r, uint g, uint b);`

## Arguments:
* uint r: the red component, from 0 to 255.
* uint g: the green component, from 0 to 255.
* uint b: the blue component, from 0 to 255.

## Returns:
bool: true on success.

## Remarks:
Each color of the image is multiplied by the value of its channel divided by 255, so 255 leaves a channel unchanged and 0 removes it. The default is 255 for all three. Values above 255 are not clamped but wrap around, so 300 is treated as 44.

## Example:
```NVGT
void main() {
	graphic@ button = load_png("button.png");
	if (button is null) return;
	button.set_color_mod(128, 128, 255); // Drawn with a blue tint from now on. The pixels themselves don't change.
	game_window@ win = get_window();
	if (win is null) @win = show_window("Tinted button");
	win.render_graphic(button, 10, 10);
	wait(2000); // This also shows what was drawn.
}
```
