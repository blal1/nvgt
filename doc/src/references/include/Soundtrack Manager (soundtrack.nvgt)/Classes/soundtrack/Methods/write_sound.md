# write_sound
Turn the music into a sound object.

`sound@ soundtrack::write_sound();`

## Returns:
sound@: a sound that contains the music, or null on failure.

## Remarks:
The sound is generated in memory, and no file is written. Generate it once and keep the handle if you want to play it more than once.

## Example:
```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Press space for a jingle");
	soundtrack music;
	music.add_channel("@2t150v90o5l16CEG>C8<G>C4");
	sound@ jingle = music.write_sound();
	if (@jingle == null) {
		alert("Error", "The jingle could not be generated.");
		return;
	}
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			jingle.stop();
			jingle.play();
		}
	}
}
```
