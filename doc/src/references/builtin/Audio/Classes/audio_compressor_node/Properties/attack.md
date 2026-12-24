# attack
How many milliseconds the reduction needs to follow when audio becomes louder.

`float audio_compressor_node::attack;`

## Remarks:
The default is 10. After this time about two thirds of the way are done. Longer times let the beginning of drums and similar sounds pass, which keeps them lively. At 0 the reduction is immediate, as a limiter needs it, though this can distort low sounds slightly.
