# pause_all
Pause every sound in the pool, for example when the game is paused.

`void sound_pool::pause_all();`

## Remarks:
The sounds keep their slots while they are paused, so new sounds can only use the slots that are left.
