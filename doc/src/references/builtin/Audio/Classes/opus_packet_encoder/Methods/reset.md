# reset
Forget all previous audio, including any that is still waiting to fill a packet, to start a new stream.

`void opus_packet_encoder::reset();`

## Remarks:
The settings of the encoder are kept. The receiver should reset its opus_packet_decoder at the same point in the stream.
