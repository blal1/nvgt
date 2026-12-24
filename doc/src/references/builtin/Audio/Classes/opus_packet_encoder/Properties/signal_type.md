# signal_type
A hint about what kind of audio is being encoded, one of the opus_signal_type constants.

`int opus_packet_encoder::signal_type;`

## Remarks:
The default is OPUS_AUTO, where the encoder decides for itself. Other values are ignored.
