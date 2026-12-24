# play
Switch to a music track.

`bool music_manager::play(string track, bool blocking = false);`

## Arguments:
* string track: the file to play, optionally followed by options. See the remarks.
* bool blocking = false: if true and other music is playing, do not return until the new track has taken over.

## Returns:
bool: always true, even if the file could not be loaded. Check the `playing` property after calling `loop()` to find out whether music is playing.

## Remarks:
The track starts the next time `loop()` is called, not when this method returns. If another track is playing, that one fades out first.

The track string consists of the filename and any number of options, separated by a semicolon and a space: "filename; option; option=value". The filename must come first and must not contain an equals sign. The options can be in any order. Use exactly one space after each semicolon and none around the equals sign, because anything that is not recognized is ignored without an error.

These options control how the track repeats. If you give more than one of them, the last one counts:
* loop: repeat the main file without a gap. This is the default.
* stinger: play the track once.
* repeat=seconds: start the main file again when this many seconds are left, on top of the end that is still playing. This is useful for music that rings out at the end, for example "theme.ogg; repeat=2.5".

These options add an introduction:
* intro=filename: play this file once before the main file.
* intro_end=seconds: start the main file when this many seconds of the intro are left. Without this option it starts right at the end of the intro.

These options control how the track starts:
* f=milliseconds: fade the track in.
* startpos=seconds: start the track at this position.
* p=pitch: the pitch in percent. The default is 100.
* v=volume: the volume, where 0 is the original volume. Values below -50 are treated as -50.
* startpos=seconds: begin at this position. If there is an intro, the position is in the intro.
* instaplay: start at once, without fading out the track that is playing. This sets the next two options to 0.
* switch_f=milliseconds: how long the track that is playing takes to fade out. The default is 500.
* switch_predelay=seconds: how long to wait before this track starts if another one is playing. The default is 0.3.

Note that some options are in seconds and others in milliseconds.

The options predelay, repeat_f and repeat_intro are recognized but currently have no effect.

## Example:
```NVGT
#include "music.nvgt"

void main() {
	show_window("Play a track");
	music_manager music;
	// Play boss_intro.ogg, then boss.ogg on top of the last half second of it, and loop boss.ogg.
	music.play("boss.ogg; intro=boss_intro.ogg; intro_end=0.5; v=-10");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.loop();
	}
}
```
