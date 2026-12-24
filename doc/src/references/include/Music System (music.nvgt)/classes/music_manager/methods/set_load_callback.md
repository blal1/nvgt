# set_load_callback
Set a function that loads the sound files of the music manager, for example from a pack or from memory.

`void music_manager::set_load_callback(load_music_sound@ cb);`

## Arguments:
* load_music_sound@ cb: the function, or null to go back to the default. Its signature is `sound@ function_name(sound@ s, string filename)`.

## Remarks:
By default, files are streamed from the global `sound_default_pack`, or from disk if no such pack is set.

The function receives a sound object that is already connected to the mixer of the music manager. Load the file into this object and return it, or return null if the file could not be loaded.

## Example:
```NVGT
#include "music.nvgt"

pack_file music_pack;

sound@ load_from_pack(sound@ s, string filename) {
	if (!s.stream(filename, music_pack)) return null;
	return s;
}

void main() {
	if (!music_pack.open("music.dat")) {
		alert("Error", "Could not open music.dat");
		return;
	}
	show_window("Music from a pack");
	music_manager music;
	music.set_load_callback(load_from_pack);
	music.play("theme.ogg");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.loop();
	}
}
```
