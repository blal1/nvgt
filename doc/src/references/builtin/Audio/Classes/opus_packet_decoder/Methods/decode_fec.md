# decode_fec
Recover a lost packet from the one that was sent after it.

`float[]@ opus_packet_decoder::decode_fec(const string&in next_packet);`

## Arguments:
* const string&in next_packet: the packet that was sent right after the lost one.

## Returns:
float[]@: audio to play in place of the lost packet, or an empty array if next_packet is not valid.

## Remarks:
Afterwards pass the same packet to `decode()` to get its own audio.

This needs the encoder's `fec` property to be on and its `packet_loss_percent` to be above 0. If the packet holds no copy of the lost one, the gap is concealed as `conceal()` would do. The lost packet is assumed to have been as long as the last one that was decoded.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
