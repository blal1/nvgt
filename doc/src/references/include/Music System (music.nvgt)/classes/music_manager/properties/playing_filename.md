# playing_filename, upcoming_filename
The files of the current track and of the track that is about to replace it.

1. `const string music_manager::playing_filename;`
2. `const string music_manager::upcoming_filename;`

## Remarks:
These are empty if there is no such track. If the track has an intro that has not finished yet, you get the filename of the intro. The first property contains the name of the current track even if it is paused or has finished.

While one track is being replaced by another, `playing_filename` is still the old one. So don't use it to decide whether the music of an area has to be started: if the player enters an area and leaves it again before the change is over, the comparison says that the right track is already playing, and the music of the wrong area takes over a moment later. Remember which track you asked for last in a variable of your own, as in the example.

## Example:
```NVGT
#include "music.nvgt"

music_manager music;
string wanted_music;

void set_area_music(string filename) {
	if (filename == wanted_music) return; // Two areas with the same music, so don't restart it.
	wanted_music = filename;
	music.play(filename);
}

void main() {
	show_window("Area music");
	set_area_music("forest.ogg");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.loop();
		if (key_pressed(KEY_1)) set_area_music("forest.ogg");
		if (key_pressed(KEY_2)) set_area_music("cave.ogg");
		if (key_pressed(KEY_SPACE)) screen_reader_speak("Playing " + music.playing_filename, true);
	}
}
```
