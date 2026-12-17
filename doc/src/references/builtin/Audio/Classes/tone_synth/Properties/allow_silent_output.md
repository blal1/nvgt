# allow_silent_output
Whether the synth generates output even when no notes have been added.

`bool allow_silent_output;`

## Remarks:
When true (the default), `write_wave_sound()`, `write_wave_file()`, and `write_samples()` will succeed even if no notes have been generated, producing silent audio. When false, these methods may fail if there is no audio data.
