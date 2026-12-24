# pinned_listener
The index of a listener that the mixer is always heard from, regardless of which listener is closest.

`uint mixer::pinned_listener;`

## Remarks:
This would only matter in an engine with more than one listener. An engine currently has just one, so leave this as it is.
