# threshold
The volume in decibels above which audio is reduced.

`float audio_compressor_node::threshold;`

## Remarks:
The default is -20, and values are limited to between -100 and 0, where 0 is the loudest that can be played without distortion. The volume is that of the loudest channel at each moment.
