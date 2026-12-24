# compile_map

Global function to compile map source code to bytecode using the default map loader.

```nvgt
string compile_map(const string&in data, bool strip_debug = false, string[]@ err = null);
```

## Arguments

- const string&in data: The map source code to compile
- bool strip_debug: If true, strips debug information from bytecode (default: false)
- string[]@ err: Optional array to receive error messages

## Returns

string: The compiled bytecode, or an empty string if compilation failed.

## Remarks

This is a convenience function that uses the global `g_map_loader` instance.

Compiled bytecode can be saved to files or stored in packs, so that the map doesn't have to be compiled each time it is loaded. Bytecode is not checked when it is loaded, so never load any from a source you don't trust, see the introduction to this include.

## Example

```nvgt
#include "map.nvgt"

void main() {
    string map_source = """
        void map() {
            tile(0, 100, 0, 100, 0, 0, "arena_floor");
            zone(45, 55, 45, 55, 0, 0, "center");
        }
    """;
    
    string[] errors;
    
    // Compile the map
    string bytecode = compile_map(map_source, true, errors);
    
    if (bytecode.empty()) {
        alert("Compile Error", join(errors, "\n"));
        return;
    }
    
    // Save bytecode to a file
    file f;
    if (f.open("arena.mapdata", "wb")) {
        f.write(bytecode);
        f.close();
        alert("Success", "Map compiled and saved!");
    }
    
    // Later, load from the saved bytecode
    string loaded_bytecode = file_get_contents("arena.mapdata");
    map@ m = load_map(loaded_bytecode, false, null, errors);
    
    if (@m != null) {
        alert("Loaded", "Center zone exists: " + (m.get_zone(50, 50, 0) == "center" ? "yes" : "no"));
    }
}
```
