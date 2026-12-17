# map_loader

The map loader class handles loading map scripts (source code or bytecode) and compiling maps.

```nvgt
class map_loader {
    funcdef map@ factory_callback();
    factory_callback@ map_factory;
    string map_header_code;
    
    map@ load_map(const string&in code, bool allow_compilation, map@ map_object, string[]@ err);
    string compile_map(const string&in data, bool strip_debug = false, string[]@ err = null);
    void set_function_namespace(const string&in ns) property;
    string get_functions_namespace() const property;
}
```

## Overview

The `map_loader` class provides the infrastructure for loading maps from AngelScript source code or precompiled bytecode. It manages the compilation, binding of imported functions from the `map_functions` namespace, and execution of map scripts.

For simple use cases, you can use the global `load_map()` and `compile_map()` functions which operate on a default `map_loader` instance. Create your own `map_loader` when you need:

- A custom map factory for inherited map classes
- Different header code for different map types
- A different function namespace
- Multiple isolated map loading contexts

## Properties

| Property | Type | Description |
|----------|------|-------------|
| map_factory | factory_callback@ | Callback that creates new map instances |
| map_header_code | string | Code automatically included in every compiled map |
| functions_namespace | string | The namespace containing map script functions (default: "map_functions") |

## Methods

| Method | Description |
|--------|-------------|
| load_map | Load a map from source code or bytecode |
| compile_map | Compile map source code to bytecode |

## Remarks

The `map_factory` property defaults to a function that creates basic `map` instances. If you inherit from `map`, override this factory to ensure your custom constructor is called.

The `map_header_code` property lets you define common functions or variables that are automatically available in all map scripts loaded by this loader.

## Example

```nvgt
#include "map.nvgt"

// Custom map class
class dungeon_map : map {
    int difficulty;
    string name;
}

void main() {
    // Create a custom map loader
    map_loader loader;
    
    // Set custom factory
    @loader.map_factory = function() { return dungeon_map(); };
    
    // Add header code with utility functions
    loader.map_header_code = """
        void set_difficulty(int level) {
            cast<dungeon_map@>(map).difficulty = level;
        }
        void set_name(const string&in n) {
            cast<dungeon_map@>(map).name = n;
        }
    """;
    
    // Load a map using the custom loader
    string map_code = """
        void map() {
            set_name("Dark Cavern");
            set_difficulty(5);
            tile(0, 50, 0, 50, 0, 0, "stone");
        }
    """;
    
    string[] errors;
    dungeon_map@ dm = cast<dungeon_map@>(loader.load_map(map_code, true, null, errors));
    
    if (@dm != null) {
        alert(dm.name, "Difficulty: " + dm.difficulty);
    }
}
```
