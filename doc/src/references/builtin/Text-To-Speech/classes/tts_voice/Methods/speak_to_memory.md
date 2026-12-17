# speak_to_memory
Render speech to a string containing WAV audio data.

`string tts_voice::speak_to_memory(const string&in text);`

## Arguments:
* const string&in text: the text to synthesize.

## Returns:
string: a string containing WAV audio data, or an empty string if synthesis failed.

## Remarks:
This method synthesizes the given text and returns the audio as WAV-formatted data stored in a string. The resulting data can be used with the sound class's `load_pcm` method (after appropriate parsing), saved to a file, sent over a network, or processed in any other way. This is useful for caching frequently used speech or integrating TTS with custom audio pipelines.

## Example:
```nvgt
void main() {
	tts_voice v;
	string wav_data = v.speak_to_memory("Hello world");
	if (!wav_data.empty()) {
		alert("Success", "Generated " + wav_data.length() + " bytes of audio data");
		// You could save this to a file:
		// file f("speech.wav", "wb");
		// f.write(wav_data);
	}
}
```
