# reset
Forget the tile difficulties and paths cached by previous searches.

`void pathfinder::reset();`

## Remarks:
Call this whenever the map changes, such as when a door opens, and after changing allow_diagonals or search_range. The cache doesn't take these into account, nor the callback_data given to find(), so also call it when the answers of the callback depend on that data and it is different. Changing desperation_factor doesn't require a reset. If called from within the callback, the reset happens once the search ends.
