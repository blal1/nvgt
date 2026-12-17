# position
The current cursor position in beats (read only).

`double position { get; }`

## Remarks:
This property indicates where the next note or rest will be generated, measured in beats from the beginning of the composition. It can be changed using the `seek()`, `rest()`, and `rewind()` methods.
