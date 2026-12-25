# audio_splitter_node
A node that sends the audio it receives to two outputs, so that it can be processed in two different ways at once.

`audio_splitter_node(audio_engine@ engine = sound_default_engine, int channels = 0);`

## Arguments:
* audio_engine@ engine = sound_default_engine: the engine to create the node in.
* int channels = 0: the number of channels of the audio, or 0 for the engine's number of channels.

## Remarks:
This is an audio_node with one input bus and two output buses, and has all of the methods and properties of audio_node. Both output buses carry a copy of the input, and their volumes can be set independently with `set_output_bus_volume()`.

A typical use is sending a sound both straight to the speakers and to an effect such as a reverb, which is how `reverb3d::create_attachment()` works.

To send a sound or mixer into a splitter, make the splitter the endpoint of its `internal_node_chain`, as in the example. The outputs aren't connected to anything at first, so attach both.

## Example:
```nvgt
void main() {
	// A beep that is heard directly, and more quietly through an echo.
	tone_synth synth;
	synth.volume = -10;
	synth.freq_ms(500, 150);
	sound@ beep = synth.write_wave_sound();
	audio_delay_node echo(uint(sound_default_engine.sample_rate * 0.4), 0.5);
	echo.dry = 0; // The direct sound takes the other way.
	echo.attach_output_bus(0, sound_default_engine.endpoint, 0);
	audio_splitter_node both;
	both.attach_output_bus(0, sound_default_engine.endpoint, 0);
	both.attach_output_bus(1, echo, 0);
	both.set_output_bus_volume(1, 0.5);
	beep.internal_node_chain.set_endpoint(both);
	beep.play_wait();
	wait(3000); // The echo carries on after the beep.
}
```
