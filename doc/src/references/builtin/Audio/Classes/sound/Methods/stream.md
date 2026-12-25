# stream
Open a sound from a file, decoding it a little at a time as it plays rather than all at once.

`bool sound::stream(const string&in filename, const pack_interface@ pack = sound_default_pack);`

## Arguments:
* const string&in filename: the file to open.
* const pack_interface@ pack = sound_default_pack: the pack to load the file from, or null to load it from disk. By default `sound_default_pack` is used, which is null unless you have set it.

## Returns:
bool: true if the file could be opened, false otherwise.

## Remarks:
Streaming uses very little memory however long the file is, which makes it right for music and long ambiences. It costs a little more processing while playing than a sound loaded with `load()`, and seeking can be slower.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Press space to pause or resume, escape to quit");
	sound music;
	if (!music.stream("C:/Windows/media/Ring05.wav")) { // Comes with Windows, use a sound of your own on other systems.
		alert("Error", "The music could not be opened.");
		return;
	}
	music.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			if (music.paused) music.play_looped();
			else music.pause();
		}
	}
}
```
