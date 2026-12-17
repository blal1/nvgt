# acoustic_absorption_low
The fraction of low-frequency sound energy absorbed by this material.

`float acoustic_absorption_low;`

## Remarks:
Absorption controls how much sound energy is lost when sound waves hit a surface. A value of 0 means no absorption (all energy reflected), while 1 means full absorption (no reflection). This property affects low frequencies, typically around 400 Hz.

Soft materials like carpet and foam have high absorption values, while hard materials like concrete and metal have low values. The default for a generic material is 0.10.

This property is used by acoustic simulation systems such as the nvgt_phonon plugin's sound_environment. See also `acoustic_absorption_mid` and `acoustic_absorption_high`.
