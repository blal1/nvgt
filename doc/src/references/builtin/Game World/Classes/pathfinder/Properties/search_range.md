# search_range
How far from the start a search may go on each axis, or 0 for no limit.

`int pathfinder::search_range;`

## Remarks:
Limiting the range stops a search for an unreachable destination from exploring an entire large map. A destination further away than this has no path.

In current versions, a search also fails if it touches any tile beyond the range, even if a path within the range exists. Choose a value well above the distance you expect, or let the callback return 10 for tiles that are too far away, which has no such side effect.
