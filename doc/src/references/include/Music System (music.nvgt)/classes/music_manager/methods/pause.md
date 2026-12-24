# pause, resume
Pause the music and continue it later.

1. `bool music_manager::pause(int fade_ms = 0, bool blocking = false);`
2. `bool music_manager::resume(int fade_ms = 0);`

## Arguments:
* int fade_ms = 0: how long the fade takes, in milliseconds.
* bool blocking = false: if true, do not return until the music has faded out (1).

## Returns:
bool: true on success. `pause()` returns false if no music is playing, and `resume()` returns false if there is no track or it is already playing.

## Remarks:
Pausing currently fades the music to silence but does not stop its position from advancing. After resuming, you hear the music where it would have been without the pause. To continue from the same place, keep the position yourself with a sound object instead of a music manager.

If a stinger has finished, `resume()` plays it again.

## Example:
```NVGT
#include "music.nvgt"

void main() {
	show_window("Press P to pause");
	music_manager music;
	music.play("theme.ogg");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.loop();
		if (key_pressed(KEY_P)) {
			if (music.playing) music.pause(300);
			else music.resume(300);
		}
	}
}
```
