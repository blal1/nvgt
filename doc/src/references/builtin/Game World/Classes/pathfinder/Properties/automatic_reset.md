# automatic_reset
Whether the cache is reset before every search, for maps that change often.

`bool pathfinder::automatic_reset;`

## Remarks:
This defaults to false. The result is the same as calling reset() before each find(), so nothing is remembered from one search to the next.
