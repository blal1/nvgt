# dtx
Whether the encoder sends almost nothing during silence.

`bool opus_packet_encoder::dtx;`

## Remarks:
The default is false. While it is on, packets that are 1 or 2 bytes long hold nothing new and need not be sent. If you leave them out, have the receiver call `opus_packet_decoder::conceal()` in their place, or stop playing until the next packet.
