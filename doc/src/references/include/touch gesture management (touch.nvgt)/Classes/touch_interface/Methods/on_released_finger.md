# on_released_finger
Called when a finger is lifted from the screen.

`void touch_interface::on_released_finger(touch_screen_finger@ finger);`

## Arguments:
* touch_screen_finger@ finger: the finger that was lifted.

## Remarks:
Use this to end something that began with a gesture and lasts for as long as the finger is down. It's called after the method for a compound swipe. A tap can be reported after it, see `is_tap_chain_supported`.
