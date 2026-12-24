# sound_pool_default_y_elevation
Whether sound pools treat the y coordinate as up and down instead of forward and backward. The default is false.

`bool sound_pool_default_y_elevation;`

## Remarks:
Set this to true at the start of a game where y is the height, such as a side-scroller. It is copied to the `y_is_elevation` property of a pool when the pool is created and each time one of its update_listener methods is called.
