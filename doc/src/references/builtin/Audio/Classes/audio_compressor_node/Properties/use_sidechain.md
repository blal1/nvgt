# use_sidechain
Whether the volume of the input bus 1 decides about the reduction, rather than that of the audio itself.

`bool audio_compressor_node::use_sidechain;`

## Remarks:
The default is false, in which case anything attached to the input bus 1 has no effect. If this is true and nothing plays there, nothing is reduced.
