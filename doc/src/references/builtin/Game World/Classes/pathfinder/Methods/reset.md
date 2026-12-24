# reset
Forget the tile difficulties and paths cached by previous searches.

`void pathfinder::reset();`

## Remarks:
Call this whenever the map changes, such as when a door opens. The cache doesn't take the callback_data given to find() into account either, so also call it when the answers of the callback depend on that data and it is different. Changing allow_diagonals, search_range or desperation_factor doesn't require a reset. If called from within the callback, the reset happens once the search ends.
