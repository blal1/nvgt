# load_map

Global function to load a map from source code or bytecode using the default map loader.

```nvgt
map@ load_map(const string&in code, bool allow_compilation = true, map@ map_object = null, string[]@ err = null);
```

## Arguments

- const string&in code: The map source code or bytecode
- bool allow_compilation: If true (default), allows compiling source code; if false, expects bytecode
- map@ map_object: Optional existing map object to populate
- string[]@ err: Optional array to receive error messages

## Returns

map@: A handle to the loaded map, or null if loading failed.

## Remarks

This is a convenience function that uses the global `g_map_loader` instance. For most applications, this is all you need.

The map script must contain a `void map()` function that defines the map's areas using functions from the `map_functions` namespace like `tile()`, `zone()`, `seed()`, and `choice()`.

## Example

```nvgt
#include "map.nvgt"

void main() {
    string map_code = """
        void map() {
            seed();  // Random seed
            
            // Create a 100x100 map with random terrain
            for (int x = 0; x < 100; x += 10) {
                for (int y = 0; y < 100; y += 10) {
                    string terrain = choice({"grass", "grass", "grass", "dirt", "sand"});
                    tile(x, x + 10, y, y + 10, 0, 0, terrain);
                }
            }
            
            // Add spawn points
            zone(0, 10, 0, 10, 0, 0, "spawn_blue");
            zone(90, 100, 90, 100, 0, 0, "spawn_red");
        }
    """;
    
    string[] errors;
    map@ m = load_map(map_code, true, null, errors);
    
    if (@m == null) {
        alert("Error", "Failed to load map:\n" + join(errors, "\n"));
        return;
    }
    
    // The map is now ready to use
    alert("Loaded", "Tile at center: " + m.get_tile(50, 50, 0));
}
```
