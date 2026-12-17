# rate
The speaking rate of the current voice.

`float rate { get; set; }`

## Remarks:
This property controls how fast the voice speaks. The value ranges from -10.0 (slowest) to 10.0 (fastest), with 0.0 being the default/normal rate. The actual effect depends on the underlying TTS engine. The value is automatically clamped to the valid range. When switching voices, the rate setting is preserved.

## Example:
```nvgt
void main() {
	tts_voice v;
	v.rate = -5;
	v.speak_wait("This is slower speech.");
	v.rate = 0;
	v.speak_wait("This is normal speed.");
	v.rate = 5;
	v.speak_wait("This is faster speech.");
}
```
