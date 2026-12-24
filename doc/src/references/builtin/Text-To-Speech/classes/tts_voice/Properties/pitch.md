# pitch
The pitch of the current voice.

`float tts_voice::pitch;`

## Remarks:
This property controls the pitch of the synthesized speech. The value ranges from -10.0 (lowest pitch) to 10.0 (highest pitch), with 0.0 being the default/normal pitch. The actual effect depends on the underlying TTS engine, and not all engines support pitch adjustment. If the engine does not support it, this is always 0. Values outside of the range are moved to its nearest end.

## Example:
```nvgt
void main() {
	tts_voice v;
	v.pitch = -5;
	v.speak_wait("This is a lower pitch.");
	v.pitch = 0;
	v.speak_wait("This is normal pitch.");
	v.pitch = 5;
	v.speak_wait("This is a higher pitch.");
}
```
