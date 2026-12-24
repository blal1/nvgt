# packet_loss_percent
The percentage of packets that are expected to be lost on the way to the listener, from 0 to 100.

`int opus_packet_encoder::packet_loss_percent;`

## Remarks:
The default is 0, and values out of range are ignored. Expecting loss makes packets depend less on each other, and with `fec` on it decides how much of the bitrate goes to the copies.
