# stream_pcm
Play raw samples that arrive a piece at a time, such as voice chat received over a network.

1. `bool sound::stream_pcm(const float[]@ data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
2. `bool sound::stream_pcm(const int[]@ data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
3. `bool sound::stream_pcm(const int16[]@ data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
4. `bool sound::stream_pcm(const uint8[]@ data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
5. `bool sound::stream_pcm(const memory_buffer<float>&in data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
6. `bool sound::stream_pcm(const memory_buffer<int>&in data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
7. `bool sound::stream_pcm(const memory_buffer<int16>&in data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`
8. `bool sound::stream_pcm(const memory_buffer<uint8>&in data, uint sample_rate = 0, uint channels = 0, uint buffer_size = 0);`

## Arguments:
* data: the next samples to play, as `float[]`, `int[]`, `int16[]` or `uint8[]`, or a `memory_buffer` of one of those types, interleaved when there is more than one channel.
* uint sample_rate = 0: the number of frames per second, or 0 for the engine's sample rate. Only used by the first call.
* uint channels = 0: the number of channels, or 0 for the engine's channel count. Only used by the first call.
* uint buffer_size = 0: how many frames can be waiting to be played, or 0 for twice the number of frames in the first piece. Only used by the first call.

## Returns:
bool: true if all of the samples were queued, false if they are of a different type from the first call or there wasn't room for all of them.

## Remarks:
The first call closes anything that was loaded before, sets the sound up for streaming and starts playing it. Each later call adds samples to the end of what is waiting to be played, and must use the same type of data as the first. The other arguments are ignored after the first call.

The buffer holds `buffer_size` frames. If more samples arrive than there is room for, because they arrive faster than they are played or the sound isn't playing, those that don't fit are dropped and false is returned. Make the buffer large enough to absorb the jitter of whatever is sending you the audio.

A streamed sound can't be looped, paused or seeked, and playing it again with `play()` discards anything waiting to be played.

## Example:
```NVGT
void main() {
	const double pi = 3.14159265;
	int rate = 44100;
	sound s;
	uint frame = 0;
	timer t;
	while (t.elapsed < 3000) {
		// Keep about a tenth of a second queued ahead of what has been played.
		while (frame < (t.elapsed + 100) * rate / 1000) {
			float[] piece(441); // 10 milliseconds in mono.
			for (uint i = 0; i < piece.length(); i++) piece[i] = sin(2 * pi * 440 * (frame + i) / rate) * 0.3;
			s.stream_pcm(piece, rate, 1, rate); // The buffer holds up to one second.
			frame += piece.length();
		}
		wait(5);
	}
}
```
