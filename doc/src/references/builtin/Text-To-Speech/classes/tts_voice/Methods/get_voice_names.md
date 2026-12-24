# get_voice_names
Get an array of all available voice names.

`string[]@ tts_voice::get_voice_names() const;`

## Returns:
string[]@: an array containing the names of all available voices.

## Remarks:
This method is an alias for `list_voices()` provided for compatibility with legacy BGT code. It returns the same information in the same format.

## Example:
```nvgt
void main() {
	tts_voice v;
	string[]@ names = v.get_voice_names();
	for (uint i = 0; i < names.length(); i++) {
		alert("Voice " + i, names[i]);
	}
}
```
