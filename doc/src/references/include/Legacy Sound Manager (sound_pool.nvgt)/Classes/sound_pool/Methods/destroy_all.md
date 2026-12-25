# destroy_all
Stop every sound and free all slots, for example when the player leaves a map.

`void sound_pool::destroy_all();`

## Remarks:
All slot numbers you have kept are invalid afterwards.

## Example:
```NVGT
#include "sound_pool.nvgt"

sound_pool pool;

void enter_forest() {
	pool.destroy_all(); // Nothing of the village may be heard here.
	pool.play_stationary("wind.ogg", true);
	pool.play_2d("owl.ogg", 0, 0, 8, 12, true);
}

void main() {
	show_window("Leaving the village");
	pool.play_2d("market.ogg", 0, 0, 5, 5, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_RETURN)) enter_forest();
		pool.update_listener_2d(0, 0);
	}
}
```
