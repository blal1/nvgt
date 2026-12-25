# sound
A sound plays audio from a file, from memory or from a stream, and is what most games use to make noise.

`sound();`

## Remarks:
The sound class is derived from mixer, which is in turn derived from audio_node. Everything that controls how a sound is heard, such as `volume`, `pitch`, `play()`, `stop()`, `set_position_3d()`, `hrtf` and `effects_chain`, is documented in the mixer class and works the same way on a sound, with only the differences noted there. The methods and properties listed here are the ones that only make sense for a sound, such as loading audio, pausing and seeking. A sound handle can be given to anything that expects a `mixer@`, and `cast<sound>()` turns such a handle back into a sound, or into null if it is a plain mixer.

A sound created with `sound()` belongs to the default audio engine and goes into `sound_default_mixer` if one is set, use `audio_engine::sound()` to create one in another engine. Load audio into it with `load()` or one of the other loading methods, and then play it.

In a game where several sounds come from the same object, such as a character's footsteps and voice, put them into a mixer for that object and position the mixer rather than each sound, which is cheaper and moves all of them together. See the remarks of the mixer class.

Set properties such as `volume`, `pan`, `pitch` and `min_distance` after loading. While nothing is loaded, setting them has no effect and they return the value that a newly loaded sound has. The same goes for `set_position_3d()`.

Loading something else into a sound sets all of these back to their defaults, including its position in the world. The mixer that the sound was put into with `set_mixer()` and the effects in its `effects_chain` are kept, and `set_mixer()` also works before anything is loaded.

### Choosing how to load
* `load()` decodes a whole file into memory, which suits sound effects.
* `stream()` decodes a file while it plays, which suits music and long ambiences.
* `stream_url()` plays audio from the internet. The other methods don't accept URLs.
* `load_memory()` takes the bytes of a sound file that you already have in a string.
* `load_pcm()` takes raw samples, and `stream_pcm()` takes raw samples that keep arriving.
* `open()` plays from an audio_decoder, an audio_ring_buffer or a microphone.

`load()` and `stream()` read from `sound_default_pack` if it is set, or from the pack given to them, and from disk otherwise.

### Coming from BGT
A sound in the default engine uses the units you know: `volume` is in decibels from 0 down to -100, `pan` goes from -100 to 100 and `pitch` is a percentage. These things differ:
* Instead of `set_sound_storage()`, assign an open pack_file to `sound_default_pack`. The `bgt_compat.nvgt` include still provides `set_sound_storage()` for older scripts.
* BGT's `load_from_memory()` is `load_memory()`, and takes the contents of a sound file.
* There are no `sample_rate`, `channels` or `bits` properties. Call `get_data_format()`.
* The volume of the whole game is `sound_master_volume`, a variable. The output device is chosen by setting `sound_output_device` to an index of the list `sound_output_devices`.
* `seek()` also works on sounds that are streamed.
* `pan` and `volume` don't have to be calculated from the player's position. Use `set_position_3d()`.

The examples about audio use sounds that come with Windows. On other systems, use files of your own, or create replacements with the script at the beginning of the Audio and 3D Spatialization Tutorial.

## Example:
```nvgt
void main() {
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) { // Comes with Windows, use a sound of your own on other systems.
		alert("Error", "Could not load sound.");
		return;
	}
	s.play();
	// Wait for the sound to finish.
	while (s.playing) wait(5);
	alert("Done", "The sound played for " + s.length_in_milliseconds + " ms.");
}
```
