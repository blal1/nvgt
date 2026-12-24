# order
How steeply the filter cuts frequencies on either side of its band, an even number from 2 to 8.

`uint audio_band_pass_filter::order;`

## Remarks:
Higher values give a narrower band with steeper sides. Odd numbers are not supported. Higher orders cost a little more processing. Values above 8 are treated as 8.
