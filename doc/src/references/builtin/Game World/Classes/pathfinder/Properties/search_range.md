# search_range
How far from the start a search may go on each axis, or 0 for no limit.

`int pathfinder::search_range;`

## Remarks:
Limiting the range stops a search for an unreachable destination from exploring an entire large map. A destination further away than this on any axis has no path, and neither has one that can only be reached by leaving the range on the way. With a range of 10, a search from 0, 0 can thus use all tiles from -10, -10 to 10, 10.

As the range is measured from the start, paths found with a limited range are only remembered until a search starts from another tile. The difficulties of the tiles stay in the cache.
