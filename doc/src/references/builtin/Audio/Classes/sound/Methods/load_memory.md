# load_memory
Load a sound from encoded file data held in a string, such as the contents of a WAV or OGG file.

`bool sound::load_memory(const string&in data);`

## Arguments:
* const string&in data: the bytes of a sound file.

## Returns:
bool: true if the data could be decoded, false otherwise.

## Remarks:
This is useful for sound files that your game has downloaded, generated or unpacked itself. For raw samples rather than a file, use `load_pcm()`.

## Example:
```NVGT
void main() {
	string data = file_get_contents("C:/Windows/media/ding.wav"); // Comes with Windows, use a sound of your own on other systems.
	sound s;
	if (!s.load_memory(data)) {
		alert("Error", "The data could not be decoded.");
		return;
	}
	s.play_wait();
}
```
