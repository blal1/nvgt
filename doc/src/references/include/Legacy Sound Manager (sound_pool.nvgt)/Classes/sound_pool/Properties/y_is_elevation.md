# y_is_elevation
Whether the y coordinate means up and down instead of forward and backward. The two coordinates y and z then trade places.

`bool sound_pool::y_is_elevation = sound_pool_default_y_elevation;`

## Remarks:
Every update_listener method overwrites this with the global `sound_pool_default_y_elevation` property, unless you call `update_listener_3d()` with refresh_y_is_elevation set to false. In most games it is therefore easier to set the global property once.
