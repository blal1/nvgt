# position
The current cursor position in beats (read only).

`const double tone_synth::position;`

## Remarks:
This property indicates where the next note or rest will be generated, measured in beats from the beginning of the composition. `rest()` moves it forward and `seek(0)` moves it back to the start. Writing a note does not change it.
