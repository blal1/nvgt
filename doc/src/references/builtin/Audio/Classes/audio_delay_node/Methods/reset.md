# reset
Clears all audio currently stored in the delay buffer.

`void audio_delay_node::reset();`

## Remarks:
Immediately silences any pending echo tail without modifying `delay_in_frames`, `wet`, `dry`, `decay`, or any node graph connections.
