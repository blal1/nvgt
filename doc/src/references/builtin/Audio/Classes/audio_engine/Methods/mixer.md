# mixer
Create a new mixer that belongs to this engine.

`mixer@ audio_engine::mixer();`

## Returns:
mixer@: the new mixer.

## Remarks:
This is the way to create a mixer in an engine other than the default one, as `mixer()` always uses the default engine. A sound and the mixer it is put into should belong to the same engine.
