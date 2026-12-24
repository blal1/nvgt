# music_track
A single track with its intro, loop point and fades.

`music_track(string data, music_manager@ parent = null);`

## Arguments:
* string data: the name of the sound file, which can be followed by options, as described with `music_manager::play()`.
* music_manager@ parent = null: the manager whose mixer and load callback are used. Without one the track streams its files itself and plays on the default mixer.

## Remarks:
`music_manager` creates these objects, and is what a game normally uses. Create a track yourself only if you want to control it without a manager, for example to play two pieces of music at once. It must then be driven like a manager: call `loop(ticks())` in every pass of your game loop, or the intro and the loop point don't work.

If the file can't be loaded, there is no error. `playing` just stays false after `play()`.

These are the methods:
* `bool set_option(string varname, string value = "");`: applies one option, such as `set_option("v", "-10")` for `v=-10` or `set_option("stinger")` for an option without a value. Returns false if there is no such option. The constructor has already loaded the file, so the options that concern loading, such as intro and startpos, have no effect any more until the track is stopped and played again.
* `void play(int fade_ms = 0);`: starts the track, or continues it after a pause. The fade only applies when continuing. For the start use the option f.
* `void pause(int fade_ms = 0);`: fades out and pauses. `play()` continues from there.
* `void stop(int fade_ms = 0);`: fades out. When that is done, `loop()` loads the track again from the beginning.
* `void loop(uint64 t);`: does all the work that depends on time. It also starts a new track that you haven't started yourself, once its predelay is over. Pass the value of `ticks()`.

These are the properties:
* `bool playing`: true if the track can be heard. It is false once a fade to silence is complete. Read only.
* `int position`: the position in milliseconds. Read only.
* `bool paused`: true after `pause()` or `stop()`.
* `sound@ track`: the sound that is playing now, which is the intro at first if there is one.
* `sound@ next_track`: the sound prepared to follow it, or null.
* `int predelay` and `int switch_predelay`: the options of the same name, in milliseconds.
* `int switch_fade`: the option switch_f.
* `music_manager@ parent`: the manager.

## Example:
```NVGT
#include "music.nvgt"

void main() {
	show_window("Track demo");
	music_track rain("rain.ogg; v=-10");
	rain.play();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		rain.loop(ticks());
		if (key_pressed(KEY_P)) {
			if (rain.paused) rain.play(500);
			else rain.pause(500);
		}
	}
}
```
