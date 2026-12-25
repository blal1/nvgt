# pause_sound
Pause a sound.

`bool sound_pool::pause_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound was paused, false if the slot is not in use, the sound has finished or it is already paused.

## Remarks:
Use `resume_sound()` to continue the sound. A paused sound keeps its slot until it is destroyed, or until it has been resumed and finishes.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press space to switch the radio on or off");
	sound_pool pool;
	int radio = pool.play_2d("radio.ogg", 0, 0, 2, 3, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE) and !pool.pause_sound(radio)) pool.resume_sound(radio);
	}
}
```
