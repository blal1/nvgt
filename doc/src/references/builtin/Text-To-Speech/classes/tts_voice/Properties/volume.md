# volume
The volume of the current voice.

`float tts_voice::volume;`

## Remarks:
This property controls the volume of the synthesized speech. The value ranges from -100.0 (quietest/muted) to 0.0 (loudest/full volume), with -50.0 being approximately half volume. The scale is the same as in BGT. Values outside of the range are moved to its nearest end, so any positive number means full volume. When you select another voice, the volume is applied to it without its fraction.

## Example:
```nvgt
void main() {
	tts_voice v;
	v.volume = 0;
	v.speak_wait("Full volume.");
	v.volume = -20;
	v.speak_wait("Reduced volume.");
	v.volume = -50;
	v.speak_wait("Half volume.");
}
```
