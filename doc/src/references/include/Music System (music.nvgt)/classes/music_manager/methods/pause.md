# pause, resume
Pause the music and continue it later.

1. `bool music_manager::pause(int fade_ms = 0, bool blocking = false);`
2. `bool music_manager::resume(int fade_ms = 0);`

## Arguments:
* int fade_ms = 0: how long the fade takes, in milliseconds.
* bool blocking = false: if true, do not return until the music has faded out (1).

## Returns:
bool: true on success. `pause()` returns false if no music is playing or about to start, and `resume()` returns false if there is no track, or it is already playing or about to start.

## Remarks:
The music resumes from where it was paused. With a fade, the music only stops once it has become silent, which `loop()` takes care of, so keep calling it.

If one track is just being replaced by another, the old one finishes its fade out and the new one is held back until you resume. A track that is still waiting because of its predelay option can be paused too.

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
