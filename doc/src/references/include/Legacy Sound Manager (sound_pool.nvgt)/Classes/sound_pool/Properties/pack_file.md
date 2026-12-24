# pack_file
The pack that sounds are loaded from when a play method is not given one. The default is null.

`pack_interface@ sound_pool::pack_file;`

## Remarks:
If this is null as well, the global `sound_default_pack` is used, and if that is not set either, sounds are loaded from disk. You can assign a `pack_file` object, as in the example.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	pack_file sounds;
	if (!sounds.open("sounds.dat")) {
		alert("Error", "Could not open sounds.dat");
		return;
	}
	show_window("Pack demo");
	sound_pool pool;
	@pool.pack_file = sounds;
	int slot = pool.play_stationary("intro.ogg", false);
	while (pool.sound_is_playing(slot)) wait(5);
}
```
