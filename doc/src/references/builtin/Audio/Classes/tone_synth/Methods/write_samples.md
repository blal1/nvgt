# write_samples
Get the generated audio as an array of raw 16-bit samples.

`int16[]@ tone_synth::write_samples();`

## Returns:
int16[]@: the samples, interleaved left and right, or null if there is nothing to write.

## Remarks:
This method returns the raw PCM data as 16-bit samples. The data is stereo (2 channels) at the sample rate returned by the `sample_rate` property. To play samples you have changed, give them to `sound::load_pcm()`.

Fails if nothing has been written. If only rests have been written, it fails unless `allow_silent_output` is true.
