# position_ms
The current cursor position in milliseconds (read only).

`int position_ms { get; }`

## Remarks:
This property indicates where the next note or rest will be generated, measured in milliseconds from the beginning of the composition. It can be changed using the `seek_ms()`, `rest_ms()`, and `rewind_ms()` methods.
