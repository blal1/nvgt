# acoustic_transmission_low
The fraction of low-frequency sound energy transmitted through this material.

`float acoustic_transmission_low;`

## Remarks:
Transmission controls how much sound passes through a surface rather than being reflected or absorbed. A value of 0 means no transmission (fully blocked), while 1 means full transmission (completely transparent to sound). This property affects low frequencies, typically around 400 Hz.

Thin or porous materials have higher transmission values, while thick, dense materials have lower values. Low frequencies typically transmit better than high frequencies through most materials. The default for a generic material is 0.100.

This property is used by acoustic simulation systems such as the nvgt_phonon plugin's sound_environment. See also `acoustic_transmission_mid` and `acoustic_transmission_high`.
