# rate
The speaking rate of the current voice.

`float tts_voice::rate;`

## Remarks:
This property controls how fast the voice speaks. The value ranges from -10.0 (slowest) to 10.0 (fastest), with 0.0 being the default/normal rate. The actual effect depends on the underlying TTS engine. Some engines, such as SAPI on Windows, drop the fraction. Values outside of the range are moved to its nearest end. When you select another voice, the rate is applied to it without its fraction.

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
