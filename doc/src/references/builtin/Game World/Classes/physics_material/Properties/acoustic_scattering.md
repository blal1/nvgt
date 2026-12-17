# acoustic_scattering
How much sound is scattered (diffused) rather than reflected specularly by this material.

`float acoustic_scattering;`

## Remarks:
Scattering controls how diffusely sound bounces off a surface. A value of 0 means perfect specular reflection (like a mirror for sound), while 1 means fully diffuse scattering in all directions. The default for a generic material is 0.05.

Rough or irregular surfaces like gravel, sand, and foliage have high scattering values, while smooth surfaces like glass and marble have low values.

This property is used by acoustic simulation systems such as the nvgt_phonon plugin's sound_environment.
