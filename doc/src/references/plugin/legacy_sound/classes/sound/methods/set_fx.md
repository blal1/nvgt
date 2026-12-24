# set_fx
Add an effect to a sound, change it or remove it. Mixers have the same method.

`bool sound::set_fx(const string&in fx, int index = -1);`

## Arguments:
* const string&in fx: the effect and its parameters, separated by colons, or an empty string to remove effects.
* int index = -1: where to insert the effect in the list of effects, or which effect to remove. -1 means the end of the list when adding, and all effects when removing.

## Returns:
bool: do not rely on this value. It is currently false when the first effect is added successfully, and true for many errors.

## Remarks:
You can begin the string with a name of your choice that starts with a dollar sign, such as "$muffle:lowpass:800:0:0.7". Setting another effect of the same type with the same name changes the existing one instead of adding a second, and passing only the name removes it.

These effects are available. All parameters are required unless noted otherwise. Apart from the first two effects, the parameters are passed on to the BASS library, and the documentation of BASS and BASS_FX describes their ranges.
* volume:level, where 1 is unchanged and each 0.01 less is one decibel quieter
* lvolume:factor, where 1 is unchanged, 0.5 is half the amplitude and 2 is twice the amplitude
* lowpass, highpass or bandpass:frequency:bandwidth:q, where the frequency is in hertz
* reverb:input gain:mix:time:high frequency ratio
* i3DL2reverb:room:room HF:room rolloff factor:decay time:decay HF ratio:reflections:reflections delay:reverb:reverb delay:diffusion:density:HF reference
* freeverb:dry mix:wet mix:room size:damping:width:freeze, where freeze is optional and can be 1
* echo4:dry mix:wet mix:feedback:delay:stereo, where stereo is 1 or 0
* chorus:dry mix:wet mix:feedback:minimum sweep:maximum sweep:rate
* phaser or autowah:dry mix:wet mix:feedback:rate:range:frequency
* distortion:drive:dry mix:wet mix:feedback:volume
* compressor2:gain:threshold:ratio:attack:release
* damp:target:quiet:rate:gain:delay
* pitchshift:factor:semitones, where semitones is optional
* rotate:rate

The effects of a sound are removed when it is closed or when another file is loaded.

## Example:
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	show_window("Press space to muffle the music");
	sound s;
	if (!s.load("music.ogg")) return;
	s.play_looped();
	bool muffled = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			muffled = !muffled;
			s.set_fx(muffled ? "$muffle:lowpass:800:0:0.7" : "$muffle");
		}
	}
}
```
