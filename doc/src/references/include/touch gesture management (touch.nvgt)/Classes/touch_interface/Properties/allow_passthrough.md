# allow_passthrough
Should gestures that this interface receives also be passed on to older interfaces that cover the same point?

`bool touch_interface::allow_passthrough = false;`

## Remarks:
This makes it possible for several interfaces to react to the same gesture, for example one that plays a click for every touch in addition to the one that controls the game.
