# position_ms
The current cursor position in milliseconds (read only).

`const int tone_synth::position_ms;`

## Remarks:
This property indicates where the next note or rest will be generated, measured in milliseconds from the beginning of the composition. `rest_ms()` moves it forward and `seek_ms(0)` moves it back to the start. Writing a note does not change it.
