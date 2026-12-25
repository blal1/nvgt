# decode
Decode a packet.

`float[]@ opus_packet_decoder::decode(const string&in packet);`

## Arguments:
* const string&in packet: the packet as it was returned by the encoder.

## Returns:
float[]@: the audio in the packet, with the samples of the channels taking turns, or an empty array if the packet is not valid.

## Remarks:
If the packet is not valid the decoder stays as it was, and `SOUNDSYSTEM_LAST_ERROR` is set to `AUDIO_ERROR_STATE_INVALID_DATA`. Treat it as lost in that case.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
