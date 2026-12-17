# acoustic_transmission_high
The fraction of high-frequency sound energy transmitted through this material.

`float acoustic_transmission_high;`

## Remarks:
Transmission controls how much sound passes through a surface rather than being reflected or absorbed. A value of 0 means no transmission (fully blocked), while 1 means full transmission (completely transparent to sound). This property affects high frequencies, typically around 15 kHz.

High frequencies are blocked more easily than low frequencies by most materials, so this value is typically lower than `acoustic_transmission_low`. The default for a generic material is 0.030.

This property is used by acoustic simulation systems such as the nvgt_phonon plugin's sound_environment. See also `acoustic_transmission_low` and `acoustic_transmission_mid`.
