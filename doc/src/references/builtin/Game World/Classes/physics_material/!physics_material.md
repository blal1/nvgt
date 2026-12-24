# physics_material
A material describes the physical and acoustic properties of a surface.

`physics_material@ physics_material_create(float friction = 0.2f, float restitution = 0.0f, const string&in name = "");`

## Remarks:
A physics_material describes a kind of surface. When you create a physics shape with a material, bodies created from that shape start with the material's friction and restitution values. The material's acoustic properties control how sound interacts with surfaces in acoustic simulations such as the nvgt_phonon plugin's sound_environment.

Materials have three sets of properties:
* **Physical**: friction (resistance to sliding) and restitution (bounciness).
* **Acoustic absorption**: how much sound energy is absorbed at low, mid, and high frequencies.
* **Acoustic transmission**: how much sound passes through the material.

There is also `acoustic_scattering`, how diffusely sound is reflected, and `acoustically_transparent`, which makes sound ignore the surface altogether.

NVGT includes many built-in materials: generic, brick, concrete, ceramic, gravel, carpet, glass, plaster, wood, metal, rock, sand, snow, soil, foliage, water, drywall, marble, asphalt, grass, fabric, cardboard, plastic, rubber, foam, and ice. Use `physics_material_get()` to retrieve one by name, or `physics_material_list()` to get all available names.

To create a custom material, use `physics_material_create()`. You can optionally register it with `physics_material_register()` to make it available by name, and define its acoustic properties with `physics_material_define_acoustics()`.
