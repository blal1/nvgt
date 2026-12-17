# sound_pool
This class provides a convenient way of managing sounds in an environment, with 1 to 3 dimensions. The sound_pool_item class holds all the information necessary for one single sound in the game world. Note that you should not make instances of the sound_pool_item class directly but always use the methods and properties provided in the sound_pool class.

`sound_pool(int default_item_size = 100);`

## Arguments:
* int default_item_size = 100: the number of sound items to be initialized by default.

## Remarks
The sound_pool automatically handles:
* Playing and positioning sounds based on listener and sound coordinates
* Out-of-earshot handling for looping sounds (sounds are released when too far away and reloaded when the listener returns)
* Pan, volume, and pitch adjustments based on distance and rotation
* Cleaning up finished non-persistent sounds

You must call one of the `update_listener` methods each game tick to keep sounds positioned correctly.

## Example
```nvgt
#include "sound_pool.nvgt"

void main() {
	show_window("Sound Pool Demo");
	sound_pool pool;
	pool.max_distance = 50;

	float player_x = 0;
	int ambient = pool.play_1d("ambient.ogg", null, player_x, 10, true);
	int footstep = -1;

	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_down(KEY_LEFT)) player_x -= 0.1;
		if (key_down(KEY_RIGHT)) player_x += 0.1;
		pool.update_listener_1d(player_x);
		if (key_pressed(KEY_SPACE))
			footstep = pool.play_1d("step.ogg", null, player_x, player_x, false);
	}
	pool.destroy_all();
}
```