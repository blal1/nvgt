# release_time
How many milliseconds the reduction needs to end when audio becomes quieter.

`float audio_compressor_node::release_time;`

## Remarks:
The default is 150. After this time about two thirds of the way are done. If it is short, the volume can be heard to pump. To lower music while somebody speaks, half a second or more keeps it from returning between the words.
