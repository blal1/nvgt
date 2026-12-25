# sound_pool
Manages the sounds of a game world with 1 to 3 dimensions.

`sound_pool(int default_item_size = 100);`

## Arguments:
* int default_item_size = 100: the number of slots, which is the number of sounds that the pool can hold at once.

## Remarks:
The pool takes care of these things:
* It positions each sound relative to the listener.
* It closes looping sounds that are further away than `max_distance`, and loads them again when the listener returns.
* It frees the slots of non-looping sounds that have finished, unless they are persistent.

The number of slots is fixed when the pool is created. When all of them are taken, the play methods return -1. Paused sounds keep their slot, and looping sounds take one even while they are out of range, so on a map with many of them pass a larger number.

You must call one of the update_listener methods whenever the player moves or turns. Calling it on every iteration of the game loop is the simplest way, and also makes the pool notice looping sounds that come into range.

Do not move the listener of the sound engine as well. See the introduction to this include.

The include also contains a `sound_pool_item` class, which the pool uses to store one sound. You can reach these objects through the `items` property.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Sound Pool Demo");
	sound_pool pool;
	pool.max_distance = 50;
	float x = 0;
	pool.play_1d("ambient.ogg", x, 10, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) {
			x -= 1;
			pool.play_stationary("step.ogg", false);
		}
		if (key_pressed(KEY_RIGHT)) {
			x += 1;
			pool.play_stationary("step.ogg", false);
		}
		pool.update_listener_1d(x);
	}
	pool.destroy_all();
}
```
