# write_wave_file
Write the generated audio to a wave file.

`bool tone_synth::write_wave_file(const string&in filename);`

## Arguments:
* const string&in filename: the path of the file to write.

## Returns:
bool: true on success, false on failure.

## Remarks:
The filename can be an absolute or relative path. Fails if nothing has been written. If only rests have been written, it fails unless `allow_silent_output` is true.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.note("C4", 2);
	synth.note("E4", 2);
	synth.note("G4", 2);
	synth.rest(2);
	if (synth.write_wave_file("chord.wav"))
		alert("Done", "Wave file saved.");
	else
		alert("Error", "Failed to save wave file.");
}
```
