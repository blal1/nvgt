# waveform_type
The type of waveform used for subsequently generated notes.

`int tone_synth::waveform_type;`

## Remarks:
The waveform type determines the timbre of the generated tones:
* 1 = sawtooth
* 2 = square
* 3 = sine
* 4 = triangle

A new tone_synth uses a sine wave, and `reset()` changes it to sawtooth. Other values are ignored.

Because of a fault in the current version, reading this property does not give back the value that was set, except for 2. Keep the value in a variable of your own if you need it.

Each waveform has a distinct sound character. Sine waves are pure and smooth, square waves are harsh and buzzy, sawtooth waves are bright and cutting, and triangle waves are soft and mellow.
