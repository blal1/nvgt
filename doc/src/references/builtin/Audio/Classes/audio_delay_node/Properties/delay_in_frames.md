# delay_in_frames
Gets or sets the delay length in audio frames.

`uint audio_delay_node::delay_in_frames;`

## Remarks:
Changing this property reallocates and clears the internal delay buffer in place without breaking existing node graph connections. Setting it to `0` disables the delay line and passes through the dry signal only.
