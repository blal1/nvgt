# allow_silent_output
Whether a tune that contains only rests can be written.

`bool tone_synth::allow_silent_output;`

## Remarks:
The default is false, though `reset()` sets it to true. When it is false, `write_wave_sound()`, `write_wave_file()` and `write_samples()` fail for a tune without any notes. When it is true they produce silence as long as the rests. A synth to which nothing at all has been written always fails.
