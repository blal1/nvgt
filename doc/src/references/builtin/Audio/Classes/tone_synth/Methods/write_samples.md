# write_samples
Get the generated audio as an array of raw 16-bit samples.

`int16[]@ write_samples();`

## Returns:
int16[]@: an array of 16-bit signed integer samples, or null on failure.

## Remarks:
This method returns the raw PCM data as 16-bit samples. The data is stereo (2 channels) at the sample rate returned by the `sample_rate` property. This is useful for further processing or analysis of the generated audio.
