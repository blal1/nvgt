# bitrate
The number of bits to use for each second of audio, from 6000 to 510000.

`int opus_packet_encoder::bitrate;`

## Remarks:
The default is 32000 for each channel that is encoded, which is plenty for speech. Values out of range are ignored.

This doesn't include what the network adds to each packet, which for short packets can be more than the audio itself.
