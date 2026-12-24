# Music System
This include plays the music of a game. It fades from one track to the next, loops tracks, plays an introduction before a loop, and can play short pieces (stingers) once.

`#include "music.nvgt"`

Create one `music_manager`, call its `play()` method with the name of a sound file whenever the music should change, and call its `loop()` method in your game loop.

## Example
```NVGT
#include "music.nvgt"

void main() {
	show_window("Music demo");
	music_manager music;
	music.volume = -15;
	music.play("menu.ogg");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.loop();
		if (key_pressed(KEY_1)) music.play("menu.ogg");
		if (key_pressed(KEY_2)) music.play("battle.ogg; intro=battle_intro.ogg"); // The intro is played once, then battle.ogg loops.
		if (key_pressed(KEY_3)) music.play("victory.ogg; stinger; instaplay"); // Plays once, without waiting for a fade.
		if (key_pressed(KEY_P)) music.stop(1000);
	}
	// Fade out before the game closes.
	music.stop(500, true);
}
```

The options that can follow the filename are described with the `play()` method.
