# set_language
Filter the available voices by language and refresh the voice list.

`bool tts_voice::set_language(const string&in language);`

## Arguments:
* const string&in language: the language code to filter by (e.g., "en-US"), or an empty string to show all voices.

## Returns:
bool: true if at least one voice matches the language filter, false if no voices match.

## Remarks:
After calling this method, the voice list will only contain voices that match the specified language. The `voice_count` property and voice indices will reflect the filtered list. Pass an empty string to remove the filter and show all voices again.

## Example:
```nvgt
void main() {
	tts_voice v;
	alert("Total voices", v.voice_count);
	if (v.set_language("en-US")) {
		alert("US English voices", v.voice_count);
		v.speak("I can speak US English.");
		while (v.speaking) {}
	}
	v.set_language(""); // Reset filter
	alert("All voices again", v.voice_count);
}
```
