# language
The current language filter applied to the voice list.

`string language { get; }`

## Remarks:
This read-only property returns the language code that is currently being used to filter the available voices. If no language filter is set, an empty string is returned. Use `set_language()` to change the filter.

## Example:
```nvgt
void main() {
	tts_voice v;
	alert("Current filter", v.language.empty() ? "None" : v.language);
	v.set_language("en-US");
	alert("After filter", v.language);
}
```
