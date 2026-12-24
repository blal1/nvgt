# mixer
The mixer that new sounds are played through, or null for the default. The default is null.

`mixer@ sound_pool::mixer;`

## Remarks:
Use this to control the volume of the whole pool at once, or to add effects to it. The mix argument of the extended play methods takes precedence over this property. Changing it does not affect sounds that are already in the pool.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Volume");
	sound_pool pool;
	mixer world;
	@pool.mixer = world;
	pool.play_stationary("wind.ogg", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_HOME) and world.volume < 0) world.volume += 2;
		if (key_pressed(KEY_END)) world.volume -= 2;
	}
}
```
