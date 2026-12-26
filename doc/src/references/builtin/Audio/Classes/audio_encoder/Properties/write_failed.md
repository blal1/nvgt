# write_failed
Whether some of the encoded audio couldn't be written since the encoder was opened, for example because the disk is full.

`const bool audio_encoder::write_failed;`

## Remarks:
Audio that comes from a node attached to the encoder is written by the audio thread, so no function of your script can fail at that moment. Look at this property now and then during a long recording to notice that it can no longer be saved.

The first failure is remembered until the encoder is opened again, so the property still tells you about it after `close()`. The encoder isn't closed by itself. What was written before the failure is usually still usable, but the audio is incomplete.

Closing the encoder sets the error that `get_last_error()` and `get_last_error_text()` return, so call `close()` to learn the reason.

## Example:
```NVGT
#pragma console
void main() {
	audio_engine e(AUDIO_ENGINE_NO_DEVICE, 44100, 2); // Nothing is played.
	audio_opus_encoder recorder(e);
	if (!recorder.open("recording.opus", 48000, 2)) {
		println("The recording can't begin: " + get_last_error_text());
		return;
	}
	recorder.attach_output_bus(0, e.endpoint, 0);
	mixer@ game = e.mixer();
	game.internal_node_chain.set_endpoint(recorder); // Everything that this mixer plays is recorded.
	for (int i = 0; i < 100 && !recorder.write_failed; i++) e.read(441); // An engine with a device does this by itself.
	recorder.close();
	if (recorder.write_failed) println("The recording is incomplete: " + get_last_error_text());
	else println("The recording was saved.");
}
```
