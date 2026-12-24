# physics_material_list
List the names of all known materials.

`string[]@ physics_material_list();`

## Returns:
string[]@: the name of every material that `physics_material_get()` can find.

## Example:
```NVGT
void main() {
	string[]@ names = physics_material_list();
	names.sort_ascending();
	string text;
	for (uint i = 0; i < names.length(); i++) {
		physics_material@ m = physics_material_get(names[i]);
		text += names[i] + ": friction " + round(m.friction, 2) + ", restitution " + round(m.restitution, 2) + "\n";
	}
	info_box("Materials", names.length() + " materials", text);
}
```
