# opus_get_packet_duration
Find out how much audio a raw Opus packet holds without decoding it.

`float opus_get_packet_duration(const string&in packet);`

## Arguments:
* const string&in packet: a packet such as those made by an opus_packet_encoder.

## Returns:
float: the duration in milliseconds, or 0 if the packet is not valid.

## Remarks:
A server can use this to drop invalid packets instead of passing them on, and to notice somebody who sends more audio than time has passed.
