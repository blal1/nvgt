# flush
Encode the audio that is still waiting to fill a packet, at the end of a transmission.

`string opus_packet_encoder::flush();`

## Returns:
string: a packet that is filled up with silence, or an empty string if no audio was waiting.
