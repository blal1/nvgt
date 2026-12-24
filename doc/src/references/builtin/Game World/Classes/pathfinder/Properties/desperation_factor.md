# desperation_factor
How much more willing the pathfinder is to cross difficult tiles, from 0 to 10.

`int pathfinder::desperation_factor;`

## Remarks:
This is subtracted from the difficulty of every tile that can be crossed, so that with a desperation factor of 5 a tile of difficulty 5 costs no more than open ground. Tiles of difficulty 10 or more stay impassable. It never opens a route that was closed before. It makes characters who are in a hurry take a short way through difficult terrain instead of a detour around it.

This defaults to 0. Values outside 0 to 10 are ignored.
