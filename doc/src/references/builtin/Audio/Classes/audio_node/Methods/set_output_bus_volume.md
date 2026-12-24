# set_output_bus_volume
Set the volume of an output bus.

`bool audio_node::set_output_bus_volume(uint bus, float volume);`

## Arguments:
* uint bus: the number of the bus, starting at 0.
* float volume: a linear multiplier applied to the audio leaving this bus, where 1 is unchanged.

## Returns:
bool: true if the volume was set.

## Remarks:
This is a cheap way to fade the audio going to one particular destination without affecting the other buses of the node.

## Example:
```NVGT
// A splitter sends one signal to two places. The volume of each output bus sets how much goes there.
void main() {
	audio_engine e(AUDIO_ENGINE_NO_DEVICE, 48000, 2);
	audio_splitter_node splitter(e, 2);
	splitter.attach_output_bus(0, e.endpoint, 0); // The dry signal.
	audio_freeverb_node reverb(e);
	reverb.attach_output_bus(0, e.endpoint, 0);
	splitter.attach_output_bus(1, reverb, 0);
	splitter.set_output_bus_volume(1, 0.3); // Only a little reverb.
	alert("Splitter", "The reverb receives " + round(splitter.get_output_bus_volume(1) * 100, 0) + " percent"); // 30 percent
}
```
