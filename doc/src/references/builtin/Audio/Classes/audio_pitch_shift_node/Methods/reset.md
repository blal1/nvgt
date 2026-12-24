# reset
Forget the audio that the node still holds.

`void audio_pitch_shift_node::reset();`

## Remarks:
Use this before playing something else through the node, so that the end of what was played before isn't heard. The pitch isn't changed.
