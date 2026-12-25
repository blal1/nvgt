# sound_pool_default_y_elevation
Whether sound pools treat the y coordinate as up and down instead of forward and backward. The default is false.

`bool sound_pool_default_y_elevation;`

## Remarks:
Set this to true at the start of a game where y is the height, such as a side-scroller. It is copied to the `y_is_elevation` property of a pool when the pool is created and each time one of its update_listener methods is called.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	sound_pool_default_y_elevation = true; // Before the pool is created.
	show_window("Side-scroller");
	sound_pool pool;
	int x = 0, height = 0;
	pool.play_2d("bat.ogg", x, height, 6, 4, true); // 6 tiles to the right and 4 above the ground.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) x--;
		if (key_pressed(KEY_RIGHT)) x++;
		if (key_pressed(KEY_UP)) height++;
		if (key_pressed(KEY_DOWN) and height > 0) height--;
		pool.update_listener_2d(x, height);
	}
}
```
