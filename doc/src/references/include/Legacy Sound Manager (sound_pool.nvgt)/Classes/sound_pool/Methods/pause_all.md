# pause_all
Pause every sound in the pool, for example when the game is paused.

`void sound_pool::pause_all();`

## Remarks:
The sounds keep their slots while they are paused, so new sounds can only use the slots that are left.

If you want to play menu sounds while the game is paused, use a second pool for them. `resume_all()` also continues sounds that you had paused one by one before.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press P to pause");
	sound_pool pool;
	bool paused = false;
	pool.play_2d("river.ogg", 0, 0, 6, 4, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_P)) {
			paused = !paused;
			if (paused) pool.pause_all();
			else pool.resume_all();
		}
		if (paused) continue; // The world stands still.
		pool.update_listener_2d(0, 0);
	}
}
```
