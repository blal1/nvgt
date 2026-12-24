# latency_in_frames
How long the node delays the audio on average, in PCM frames.

`const uint audio_pitch_shift_node::latency_in_frames;`

## Remarks:
Divide this by the engine's sample rate to get seconds. The delay moves around this value while the pitch isn't 1. To play another sound in time with a shifted one, delay it by this amount as well.
