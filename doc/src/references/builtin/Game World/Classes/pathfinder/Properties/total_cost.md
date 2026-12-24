# total_cost
The cost of the last path found, or 0 if none was.

`const float pathfinder::total_cost;`

## Remarks:
Each step costs the difficulty of the tile it leads to, less desperation_factor, plus 1, multiplied by about 1.41 for diagonal steps.
