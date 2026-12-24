# physics_material_define_acoustics
Define or update the acoustic properties of a material.

`void physics_material_define_acoustics(const string&in name, float abs_low, float abs_mid, float abs_high, float scattering, float trans_low, float trans_mid, float trans_high);`

## Arguments:
* const string&in name: the name of the material.
* float abs_low: absorption at low frequencies (around 400 Hz).
* float abs_mid: absorption at mid frequencies (around 2500 Hz).
* float abs_high: absorption at high frequencies (around 15000 Hz).
* float scattering: how much sound is scattered (0 = specular reflection, 1 = diffuse).
* float trans_low: transmission at low frequencies.
* float trans_mid: transmission at mid frequencies.
* float trans_high: transmission at high frequencies.

## Remarks:
This function sets the acoustic properties for a material. If no material with that name exists, a new one is created with a friction of 0.5 and a restitution of 0.1, and can be retrieved with `physics_material_get()`.

Absorption values range from 0 (no absorption, fully reflective) to 1 (full absorption). Transmission values control how much sound passes through the material.

The frequency bands correspond to Steam Audio's bands: low (400 Hz), mid (2500 Hz), and high (15000 Hz).

## Example:
```NVGT
void main() {
	// A new material that absorbs more than the built in carpet.
	physics_material_define_acoustics("thick_carpet", 0.3, 0.7, 0.9, 0.3, 0.02, 0.005, 0.003);
}
```
