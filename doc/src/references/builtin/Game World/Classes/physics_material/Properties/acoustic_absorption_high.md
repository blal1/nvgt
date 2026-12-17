# acoustic_absorption_high
The fraction of high-frequency sound energy absorbed by this material.

`float acoustic_absorption_high;`

## Remarks:
Absorption controls how much sound energy is lost when sound waves hit a surface. A value of 0 means no absorption (all energy reflected), while 1 means full absorption (no reflection). This property affects high frequencies, typically around 15 kHz.

Most materials absorb high frequencies more than low frequencies, so this value is often higher than `acoustic_absorption_low`. Soft materials like carpet and foam have high absorption values, while hard materials like concrete and metal have low values. The default for a generic material is 0.30.

This property is used by acoustic simulation systems such as the nvgt_phonon plugin's sound_environment. See also `acoustic_absorption_low` and `acoustic_absorption_mid`.
