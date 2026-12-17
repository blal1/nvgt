# physics_material_create
Create a new physics material with specified physical properties.

`physics_material@ physics_material_create(float friction, float restitution, const string&in name = "");`

## Arguments:
* float friction: the friction coefficient (default 0.2).
* float restitution: the restitution/bounciness coefficient (default 0.0).
* const string&in name: an optional name for the material.

## Returns:
physics_material@: the new material.

## Remarks:
This creates a new material with the specified friction and restitution. If the name matches an existing material, the new material copies that material's acoustic properties.

After creating a material, you can modify its properties and optionally register it with `physics_material_register()` to make it available by name.

## Example:
```NVGT
void main() {
	// Create a bouncy rubber material
	physics_material@ rubber = physics_material_create(0.9, 0.6, "my_rubber");
	alert("Material", "Created material with friction " + rubber.friction);
}
```
