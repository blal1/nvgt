# slider_1
The value of the left trigger (LT/L2).

`int slider_1 { get; }`

## Remarks:
Returns a value from 0 (not pressed) to 65534 (fully pressed).

To treat the trigger as a button, compare the value with a threshold such as 16384.

Controllers whose triggers are simple buttons report only the two extremes.
