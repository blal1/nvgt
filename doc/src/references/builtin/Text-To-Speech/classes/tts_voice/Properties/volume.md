# volume
The volume of the current voice.

`float volume { get; set; }`

## Remarks:
This property controls the volume of the synthesized speech. The value ranges from -100.0 (quietest/muted) to 0.0 (loudest/full volume), with -50.0 being approximately half volume. This follows a decibel-like scale where 0 is maximum and negative values reduce the volume. The value is automatically clamped to the valid range. When switching voices, the volume setting is preserved.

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
