# behind_pitch_decrease
How much the pitch of a sound is lowered when it is behind the listener, in percent of the original pitch. The default is 0.25.

`float sound_pool::behind_pitch_decrease;`

## Remarks:
A small drop in pitch makes it easier to tell front from back, particularly without HRTF. The decrease is also applied to sounds below the listener, so a sound that is both behind and below is lowered twice. Set this to 0 to turn it off.

The default is so small that hardly anyone notices it. If your players may not wear headphones, or you turn HRTF off, try values between 3 and 10.

Each sound keeps the value that this property had when the sound was played.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Walk past the beacon");
	sound_pool pool;
	pool.hrtf = false; // For loudspeakers.
	pool.behind_pitch_decrease = 6;
	int y = 0;
	pool.play_2d("beacon.ogg", 0, y, 1, 5, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP)) y++;
		if (key_pressed(KEY_DOWN)) y--;
		pool.update_listener_2d(0, y); // The pitch drops as soon as you have passed it.
	}
}
```
