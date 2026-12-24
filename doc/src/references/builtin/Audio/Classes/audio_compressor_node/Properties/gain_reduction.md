# gain_reduction
How many decibels the audio is currently reduced by.

`const float audio_compressor_node::gain_reduction;`

## Remarks:
This is 0 while nothing is reduced, and otherwise positive. It is updated each time the engine has processed some audio, and is useful to find good settings.
