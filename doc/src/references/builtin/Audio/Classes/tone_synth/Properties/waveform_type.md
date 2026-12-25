# waveform_type
The type of waveform used for subsequently generated notes.

`int tone_synth::waveform_type;`

## Remarks:
The waveform type determines the timbre of the generated tones:
* 1 = sawtooth
* 2 = square
* 3 = sine
* 4 = triangle

A new tone_synth uses sawtooth, and `reset()` goes back to it. Other values are ignored.

Each waveform has a distinct sound character. Sine waves are pure and smooth, square waves are harsh and buzzy, sawtooth waves are bright and cutting, and triangle waves are soft and mellow.

They all reach the same peak at the same `volume`, but don't sound equally loud. A square wave stands out the most, being about 3 decibels stronger on average than a sine wave, and also has many high overtones. Lower the volume for it if you mix waveforms.
