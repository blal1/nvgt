# get_time
Get the node's local clock.

`uint64 audio_node::get_time() const;`

## Returns:
uint64: the number of PCM frames the node has processed, or the time last given to `set_time()` plus the frames processed since.

## Remarks:
For the audio_engine this is instead the engine's global clock, in milliseconds unless the AUDIO_ENGINE_DURATIONS_IN_FRAMES flag is set.

This is a method and not a property, so `node.time` doesn't compile.
