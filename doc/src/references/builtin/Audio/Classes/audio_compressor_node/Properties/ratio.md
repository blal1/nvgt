# ratio
How strongly audio above the threshold is reduced.

`float audio_compressor_node::ratio;`

## Remarks:
The default is 4, which means that audio 4 decibels above the threshold is only 1 decibel above it afterwards. At 1, the lowest value, nothing changes. Very high values keep audio at the threshold, which is called limiting.
