# audio_opus_encoder
An encoder that writes compressed Ogg Opus files, which are small and suit both speech and music.

`audio_opus_encoder(audio_engine@ engine = sound_default_engine);`

## Arguments:
* audio_engine@ engine = sound_default_engine: the engine to create the encoder in.

## Remarks:
An audio_opus_encoder is an audio_encoder, and has all of its methods and properties as well as the ones listed here, which tune the encoding and can be set before or after opening it.

Opus only supports sample rates of 8000, 12000, 16000, 24000 and 48000 hertz internally, so audio at other rates is resampled to 48000 in the file. When encoding to memory, `read()` returns the encoded data so far at any time, so audio can be sent as it is recorded over a connection that keeps everything complete and in order. For voice chat, where packets can be lost and delays matter, use an opus_packet_encoder instead.

## Example:
```NVGT
void main() {
	// Convert a sound file to Opus.
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, 48000, 2); // The encoder takes samples in this format.
	audio_decoder decoder(engine);
	if (!decoder.open("C:/Windows/media/tada.wav", null, 48000, 2)) return; // So have the decoder produce it. Comes with Windows, use a sound of your own on other systems.
	audio_opus_encoder encoder(engine);
	encoder.bitrate = 96000;
	if (!encoder.open("tada.opus", 48000, 2)) return;
	while (true) {
		float[]@ samples = decoder.read(4800);
		if (samples.length() == 0) break;
		encoder.write(samples);
	}
	encoder.close();
	alert("Done", "tada.opus was written.");
}
```
