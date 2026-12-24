# legacy_sound
The legacy_sound plugin replaces NVGT's built-in sound system with the older, BASS based implementation that NVGT shipped with before its current audio engine was written. It exists so that older projects can keep running unchanged while they are migrated, and it should not be used for new projects.

To activate it, add the following lines to the beginning of your main script:

```
#pragma namespace sound new_audio
#pragma plugin legacy_sound
```

The first line moves the built-in sound system into a namespace, here called new_audio. Without it, the script does not compile, because the built-in names conflict with those of the plugin. The built-in classes remain available under that namespace, for example as `new_audio::sound`.

When the plugin is active, it registers its own versions of the `sound`, `mixer` and `sound_environment` classes in place of the built-in ones, along with the legacy `pack` class documented here. The built-in `pack_file` class is still available, but when the legacy sound class loads a sound from a pack, that pack must be a legacy `pack`. Includes such as menu.nvgt, number_speaker.nvgt and bgt_compat.nvgt detect the plugin with `#if plugin_legacy_sound` and switch to the legacy pack class automatically.

The parts of these classes that differ from the current sound system are described in this section. The largest difference in everyday use is that sounds are positioned by passing both the position of the listener and that of the sound to `set_position()` each time something moves, and that effects are set with strings, see `set_fx()`.

Packs created by the legacy `pack` class use a different file format from those created by `pack_file`, and the two classes cannot open each other's files.

## Requirements
The plugin exists for all platforms except iOS and Windows on ARM processors, for which there is no BASS library. A compiled game contains the library of the plugin as well as bass, bassmix and bass_fx. The bundler adds them by itself.

BASS mixes the sounds in a thread of its own, so there is nothing to call in your game loop except what moves your sounds.

## License
BASS and its add-ons are products of Un4seen Developments and aren't open source. NVGT's own license doesn't cover them. Read the terms on the website of BASS, un4seen.com, before you distribute a game with this plugin. BASS is free if you aren't a commercial entity and don't make any money from your game, neither through sales nor through advertising or other ways. Otherwise you must buy a license for each platform. A license that someone else has bought, such as the developer of an engine, doesn't cover your game. The add-on BASSmix is free to use with BASS. BASS_FX was written by another developer. It's free, commercial games included, as long as it is credited. These terms are in the file 3rd_party_licenses.html that comes with NVGT as they were when the documentation was written. The built-in sound system has no such restrictions, which is another reason to migrate.

The HRTF of the plugin uses Steam Audio, which is under the Apache License 2.0.

## Example
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	show_window("Legacy sound");
	sound steps;
	if (!steps.load("step.ogg")) {
		alert("Error", "step.ogg could not be loaded.");
		return;
	}
	float x = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) x -= 1;
		else if (key_pressed(KEY_RIGHT)) x += 1;
		else continue;
		steps.stop();
		steps.set_position(0, 0, 0, x, 0, 0, 0, 5, 1); // The listener, the sound, the rotation, and the steps for pan and volume.
		steps.play();
	}
}
```
