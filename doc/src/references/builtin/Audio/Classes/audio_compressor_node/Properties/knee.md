# knee
The range in decibels around the threshold in which the reduction gradually begins.

`float audio_compressor_node::knee;`

## Remarks:
The default is 6, so the reduction starts slightly 3 decibels below the threshold and is complete 3 decibels above it. This sounds less obvious than a sudden start, which a value of 0 gives. Values are limited to between 0 and 40.
