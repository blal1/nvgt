# write
Encode frames.

1. `uint audio_encoder::write(const float[]@ frames);`
2. `uint audio_encoder::write(const memory_buffer<float>& frames);`

## Arguments:
* frames: the samples to encode, interleaved, with the number of channels and at the sample rate of the encoder's engine.

## Returns:
uint: the number of frames that were encoded. This is lower than the number that you passed if the result couldn't be written.

## Remarks:
If the result can't be written, `get_last_error()` and `get_last_error_text()` tell you why, and the `write_failed` property becomes true. An encoder can keep audio for a moment before it writes it, so a failure may only show in a later call or in `close()`.

Audio can also be encoded by attaching nodes to the encoder, see the remarks of audio_encoder.

The sample rate and channels given to `open()` describe the result, not the samples passed here. To encode audio with another format, create the encoder in an engine made with that sample rate and number of channels and the AUDIO_ENGINE_NO_DEVICE flag.
