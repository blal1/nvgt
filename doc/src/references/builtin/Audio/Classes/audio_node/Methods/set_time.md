# set_time
Set the node's local clock.

`bool audio_node::set_time(uint64 local_time);`

## Arguments:
* uint64 local_time: the new time in PCM frames, or in the unit described for `get_time()` if the node is an audio_engine.

## Returns:
bool: true if the time was set.

## Remarks:
See `get_time()` for what the clock means.
