# allow_diagonals
Whether paths can move diagonally between tiles.

`bool pathfinder::allow_diagonals;`

## Remarks:
This defaults to false, so paths only move along the x, y and z axes. A diagonal step changes two coordinates at once, never all three, and it may cut between two tiles that can't be crossed. Call reset() after changing this if caching is enabled.
