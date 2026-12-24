# sound
Create a new, empty sound that belongs to this engine.

`sound@ audio_engine::sound();`

## Returns:
sound@: the new sound.

## Remarks:
This is the way to create a sound in an engine other than the default one, as `sound()` always uses the default engine. The new sound goes straight to the engine's output, even if `sound_default_mixer` is set. Load something into it with `sound::load()`.
