# set_language
Limit the list of voices to one language.

`bool tts_voice::set_language(const string&in language);`

## Arguments:
* const string&in language: the language of the voices to keep, or an empty string to show all voices again.

## Returns:
bool: true if at least one voice is left in the list, false otherwise.

## Remarks:
The text must be exactly what `get_voice_language()` returns for the voices, including uppercase and lowercase letters. As this differs between engines, and some voices have no language information at all, take the value from an existing voice instead of writing it into your code.

The indices of the voices change to match the shorter list, and another voice is selected if the current one is not part of it. If no voice matches, the list is empty and nothing can be spoken until you call this method again, so check the return value.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	tts_voice v;
	if (v.voice_count < 1) return;
	string language = v.get_voice_language(v.voice);
	if (language.empty()) {
		alert("Language", "The current voice does not tell which language it speaks.");
		return;
	}
	v.set_language(language);
	alert("Voices for " + language, join(v.list_voices(), ", "));
	v.set_language(""); // Show all voices again.
}
```
