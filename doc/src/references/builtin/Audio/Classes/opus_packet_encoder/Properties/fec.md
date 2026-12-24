# fec
Whether packets carry a low quality copy of the one before them.

`bool opus_packet_encoder::fec;`

## Remarks:
The default is false. This is Opus's in-band forward error correction, which lets `opus_packet_decoder::decode_fec()` bring back a lost packet from the one after it.

It has no effect unless `packet_loss_percent` is above 0 too. Opus also only adds the copy while it encodes audio as speech, so it is usually missing with very high bitrates, with frame durations below 10 ms, with music and with OPUS_APPLICATION_RESTRICTED_LOWDELAY.
