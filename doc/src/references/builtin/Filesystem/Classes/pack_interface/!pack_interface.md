# pack_interface
An abstract interface representing a pack file or virtual filesystem that can be used with NVGT's sound system and other components.

## Remarks:
The `pack_interface` is a base type that defines the common interface for pack files. The primary concrete implementation is `pack_file`, which provides full functionality for creating and reading pack archives.

This interface exists primarily to allow the sound system and other NVGT components to work with pack files in a type-safe manner. When you need to pass a pack file to functions like `sound.load()` or set `sound_default_pack`, you can use a `pack_file` object directly.

This class has no functions of its own, and a script class can't implement it. It supports implicit casting from `pack_file` to `pack_interface` and explicit casting back when needed.

You can't create `pack_interface` objects directly. Use `pack_file` for all pack file operations.

## Example:
```NVGT
void main() {
	pack_file p;
	if (!p.open("sounds.dat")) {
		alert("Error", "Could not open pack file");
		return;
	}

	// pack_file implicitly converts to pack_interface
	// This allows passing it to functions expecting pack_interface
	sound s;
	s.load("explosion.ogg", p);  // p is used as pack_interface

	// You can also set it as the default pack for sounds
	@sound_default_pack = p;
}
```
