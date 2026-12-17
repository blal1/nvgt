# load_map

Loads a map from source code or bytecode.

```nvgt
map@ map_loader::load_map(const string&in code, bool allow_compilation, map@ map_object, string[]@ err);
```

## Arguments

- const string&in code: The map source code or bytecode
- bool allow_compilation: If true, treats code as source and compiles it; if false, treats code as bytecode
- map@ map_object: Optional existing map object to populate; if null, creates a new one using map_factory
- string[]@ err: Optional array to receive error messages

## Returns

map@: A handle to the loaded map, or null if loading failed.

## Remarks

This method handles both source code and bytecode. When `allow_compilation` is true and the code doesn't start with bytecode markers (`\x00` or `\x01`), it compiles the source code first.

The map script must contain a `void map()` function which will be executed to populate the map with areas.

If a `map_object` is provided, it will be populated instead of creating a new instance. This is useful when you've already created a custom map instance that you want to fill with data.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map_loader loader;
    string[] errors;
    
    // Load from source code
    string source = """
        void map() {
            tile(0, 10, 0, 10, 0, 0, "grass");
        }
    """;
    
    map@ m1 = loader.load_map(source, true, null, errors);
    if (@m1 == null) {
        alert("Error", join(errors, "\n"));
        return;
    }
    
    // Compile to bytecode for later use
    string bytecode = loader.compile_map(source, false, errors);
    
    // Load from bytecode
    map@ m2 = loader.load_map(bytecode, false, null, errors);
    if (@m2 == null) {
        alert("Error", join(errors, "\n"));
        return;
    }
    
    alert("Success", "Both maps loaded successfully!");
}
```
