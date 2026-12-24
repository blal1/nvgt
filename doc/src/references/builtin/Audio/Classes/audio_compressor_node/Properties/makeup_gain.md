# makeup_gain
How many decibels to add after the reduction.

`float audio_compressor_node::makeup_gain;`

## Remarks:
The default is 0. Compressed audio is quieter, and this makes it as loud as before or louder. A limiter with makeup gain can become louder than its threshold by that much. Values are limited to between -100 and 40, and changes are smoothed over a few milliseconds.
