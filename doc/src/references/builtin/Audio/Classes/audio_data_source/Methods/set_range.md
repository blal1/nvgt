# set_range
Limit the source to a part of its audio, so that it behaves as though that part was all there is.

`bool audio_data_source::set_range(uint64 start_frame, uint64 end_frame);`

## Arguments:
* uint64 start_frame: the first frame of the range.
* uint64 end_frame: the frame after the last one of the range.

## Returns:
bool: true if the range was set.

## Remarks:
This lets one file hold several sounds, each played by limiting a source to its part.

## Example:
```NVGT
void main() {
	audio_decoder part;
	if (!part.open("C:/Windows/media/tada.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	part.set_range(0, part.sample_rate / 2); // Only the first half second exists as far as the sound is concerned.
	sound s;
	if (s.open(part)) s.play_wait();
}
```
