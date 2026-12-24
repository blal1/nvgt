# playing_filename, upcoming_filename
The files of the current track and of the track that is about to replace it.

1. `const string music_manager::playing_filename;`
2. `const string music_manager::upcoming_filename;`

## Remarks:
These are empty if there is no such track. If the track has an intro that has not finished yet, you get the filename of the intro. The first property contains the name of the current track even if it is paused or has finished.

Use this to avoid restarting music that is already playing when the player walks between two areas with the same music.

## Example:
```NVGT
#include "music.nvgt"

music_manager music;

void set_area_music(string filename) {
	if (music.playing_filename == filename) return;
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
	}
}
```
