# speak_to_memory
Get spoken text as a string that contains a wave file, instead of playing it.

`string tts_voice::speak_to_memory(const string&in text);`

## Arguments:
* const string&in text: the text to synthesize.

## Returns:
string: the contents of a complete wave file, or an empty string on failure.

## Remarks:
You can save this to disk, send it over a network or load it with the `load_memory()` method of a sound. If you only want to play it as a sound, `speak_to_sound()` is shorter.

Silence at the beginning and end is removed. This fails if the engine cannot provide its audio, which is the case for the speechd engine on Linux.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	tts_voice v;
	string data = v.speak_to_memory("Hello world");
	if (data.empty()) {
		alert("Error", "The text could not be synthesized.");
		return;
	}
	sound s;
	s.load_memory(data);
	s.pitch = 80;
	s.play_wait();
}
```
