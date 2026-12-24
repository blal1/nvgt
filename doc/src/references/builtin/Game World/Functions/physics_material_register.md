# physics_material_register
Register a material so it can be retrieved by name.

`bool physics_material_register(physics_material@ material);`

## Arguments:
* physics_material@ material: the material to register.

## Returns:
bool: true on success, false if the material is null or has no name.

## Remarks:
After registering a material, it can be retrieved with `physics_material_get()` using its name. If a material with that name already exists, it is replaced.

The material must have a non-empty name set before registering.

## Example:
```NVGT
void main() {
	physics_material@ slippery = physics_material_create(0.05, 0.1, "ice_rink");
	if (physics_material_register(slippery))
		alert("Success", "Material registered.");
	// Now it can be retrieved, also in other parts of the program.
	alert("Friction", round(physics_material_get("ice_rink").friction, 2));
}
```
