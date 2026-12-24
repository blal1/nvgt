# opDiv
Join two paths using the division operator.

1. `spec::path path::opDiv(const spec::path&in append) const;`
2. `spec::path path::opDiv(const string&in append) const;`

## Arguments:
* const spec::path&in append (1): a path to append.
* const string&in append (2): a path string to append.

## Returns:
spec::path: a new path with the components joined.

## Remarks:
This operator provides a convenient way to build paths by joining components. The `/` operator appends the right operand to the left operand, handling directory separators automatically. This does not modify the original path.

It doesn't matter whether the left side ends with a separator. If the right side is an absolute path, it is returned alone, and the left side is ignored. Keep this in mind when the right side comes from the player.

## Example:
```NVGT
void main() {
	spec::path sounds("sounds");
	spec::path footsteps = sounds / "footsteps";
	spec::path grass = footsteps / "grass1.ogg";
	alert("Full path", grass); // sounds/footsteps/grass1.ogg, or sounds\footsteps\grass1.ogg on Windows.
	// Several can also be joined in a single expression:
	spec::path save = spec::path(DIRECTORY_APPDATA) / "MyCompany" / "MyGame" / "save.dat";
	alert("Save file", save);
}
```
