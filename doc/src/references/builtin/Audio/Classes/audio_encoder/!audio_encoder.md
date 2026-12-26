# audio_encoder
The base class of the encoders, which turn samples into an audio file format such as WAV or Opus.

## Remarks:
An audio_encoder is an audio_node with one input and one output bus, and has all of the methods and properties of audio_node as well as the ones listed here, which every encoder shares. It can't be created directly, create an audio_wav_encoder or an audio_opus_encoder instead.

After opening the encoder with `open()`, audio can be given to it in two ways. Calling `write()` encodes samples that the script has, such as from a decoder or a microphone. Attaching other nodes to the encoder's input instead records whatever passes through it, such as the output of a mixer while the game plays, and as the encoder passes its input on unchanged it can be placed between a mixer and the speakers without affecting what is heard.

Close the encoder with `close()` when finished, which completes the file. The `write_failed` property then tells you whether everything could be written.

## Example:
```NVGT
void main() {
	// Record everything that a mixer plays while it is being heard.
	mixer game;
	audio_wav_encoder recorder;
	if (!recorder.open("game.wav", sound_default_engine.sample_rate, sound_default_engine.channels)) return;
	recorder.attach_output_bus(0, sound_default_engine.endpoint, 0); // What the recorder receives is still heard.
	game.internal_node_chain.set_endpoint(recorder); // The mixer now plays into the recorder.
	sound s;
	if (!s.load("C:/Windows/media/tada.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	s.set_mixer(game);
	s.play_wait();
	game.internal_node_chain.set_endpoint(sound_default_engine.endpoint); // Back to how it was.
	recorder.close();
	if (recorder.write_failed) alert("Error", "The recording is incomplete: " + get_last_error_text());
	else alert("Done", "The sound was recorded to game.wav.");
}
```
