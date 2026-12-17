# acoustic_transmission_mid
The fraction of mid-frequency sound energy transmitted through this material.

`float acoustic_transmission_mid;`

## Remarks:
Transmission controls how much sound passes through a surface rather than being reflected or absorbed. A value of 0 means no transmission (fully blocked), while 1 means full transmission (completely transparent to sound). This property affects mid frequencies, typically around 2.5 kHz.

Thin or porous materials have higher transmission values, while thick, dense materials have lower values. The default for a generic material is 0.050.

This property is used by acoustic simulation systems such as the nvgt_phonon plugin's sound_environment. See also `acoustic_transmission_low` and `acoustic_transmission_high`.
