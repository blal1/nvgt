# get_voice_language
Get the language code associated with a voice at a given index.

`string tts_voice::get_voice_language(int index) const;`

## Arguments:
* int index: the index of the voice to query (0-based).

## Returns:
string: the language code for the voice (e.g., "en-US", "es-ES"), or an empty string if the index is invalid.

## Remarks:
The text comes from the speech engine, and its form is not the same for all engines. Some voices have no language information, in which case this returns an empty string even though the index is valid. On Windows this can be the case for every installed voice, so do not depend on it. The fallback voice reports "en-us".

This method is useful for filtering voices by language when building voice selection interfaces.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```nvgt
void main() {
	tts_voice v;
	for (int i = 0; i < v.voice_count; i++) {
		string lang = v.get_voice_language(i);
		string name = v.get_voice_name(i);
		alert("Voice " + i, name + " (" + lang + ")");
	}
}
```
