# get_voice_language
Get the language code associated with a voice at a given index.

`string tts_voice::get_voice_language(int index);`

## Arguments:
* int index: the index of the voice to query (0-based).

## Returns:
string: the language code for the voice (e.g., "en-US", "es-ES"), or an empty string if the index is invalid.

## Remarks:
This method is useful for filtering voices by language when building voice selection interfaces. The language codes are typically in BCP 47 format (e.g., "en-US" for US English, "en-GB" for British English).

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
