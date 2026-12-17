# write_wave_file
Write the generated audio to a wave file.

`bool write_wave_file(const string&in filename);`

## Arguments:
* const string&in filename: the path of the file to write.

## Returns:
bool: true on success, false on failure.

## Remarks:
The filename can be an absolute or relative path. The file may take a while to create depending on the complexity of the piece.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.note("C4, E4, G4", 2);
	synth.rest(2);
	if (synth.write_wave_file("chord.wav"))
		alert("Done", "Wave file saved.");
	else
		alert("Error", "Failed to save wave file.");
}
```
