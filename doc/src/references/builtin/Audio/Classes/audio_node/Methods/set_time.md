# set_time
Set the node's local clock.

`bool audio_node::set_time(uint64 local_time);`

## Arguments:
* uint64 local_time: the new time in PCM frames, or in the unit described for the `time` property if the node is an audio_engine.

## Returns:
bool: true if the time was set.

## Remarks:
See the `time` property for what the clock means.
