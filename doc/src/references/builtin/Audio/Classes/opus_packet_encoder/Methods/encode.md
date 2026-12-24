# encode
Give the encoder more audio and get the packets that it completes.

`string[]@ opus_packet_encoder::encode(const float[]@ frames);`

## Arguments:
* const float[]@ frames: the audio to encode, of any length, with the sample rate and number of channels that the encoder was created with. The samples of the channels take turns.

## Returns:
string[]@: the finished packets from the oldest to the newest, which is an empty array if there isn't enough audio for one yet.

## Remarks:
Audio that doesn't fill a packet is kept for the next call, so what `microphone::read()` returns can be passed on directly. Samples below -1 or above 1 are clipped, and those that aren't numbers become silence.
