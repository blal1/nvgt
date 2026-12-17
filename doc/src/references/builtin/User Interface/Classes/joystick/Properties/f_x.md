# f_x
X-axis force (not supported).

`int f_x { get; }`

## Remarks:
Force feedback input data is not available through SDL's gamepad API. This property always returns 0 and is provided for compatibility with BGT code. Note that force feedback output (rumble) is available through the `vibrate` method.
