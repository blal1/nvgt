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

* factory_callback@ map_factory: Callback that creates new map instances
* string map_header_code: Code automatically included in every compiled map
* string functions_namespace: The namespace containing map script functions (default: "map_functions")

## Methods

* load_map: Load a map from source code or bytecode
* compile_map: Compile map source code to bytecode

## Remarks

The `map_factory` property defaults to a function that creates basic `map` instances. If you inherit from `map`, override this factory to ensure your custom constructor is called. It is only used when no map object is passed to `load_map()`.

The `map_header_code` property lets you define common functions or variables that are automatically available in all map scripts loaded by this loader. This code is compiled together with the map, so just like the map it can only use the functions of the `map_functions` namespace, not the classes of your game. It is not added to maps loaded from bytecode, as it is already part of them.

The functions of the namespace are collected when the loader is first used, so set `functions_namespace` before that. All loaders share one script module, called map_loader, so only one map can be loaded at a time.

## Example

```nvgt
#include "map.nvgt"

// Custom map class
class dungeon_map : map {
    int difficulty;
    string name;
}

// Functions that need the custom class belong here rather than in the header code
namespace map_functions {
    void set_difficulty(int level) {
        cast<dungeon_map@>(map).difficulty = level;
    }
    void set_name(const string&in n) {
        cast<dungeon_map@>(map).name = n;
    }
}

void main() {
    // Create a custom map loader
    map_loader loader;
    
    // Set custom factory
    @loader.map_factory = function() { return dungeon_map(); };
    
    // Add header code with a function that all maps can use
    loader.map_header_code = """
        void room(int x, int y, const string&in name) {
            tile(x, x + 9, y, y + 9, 0, 0, "stone");
            zone(x, x + 9, y, y + 9, 0, 0, name);
        }
    """;
    
    // Load a map using the custom loader
    string map_code = """
        void map() {
            set_name("Dark Cavern");
            set_difficulty(5);
            room(0, 0, "entrance");
            room(10, 0, "treasure chamber");
        }
    """;
    
    string[] errors;
    dungeon_map@ dm = cast<dungeon_map@>(loader.load_map(map_code, true, null, errors));
    
    if (@dm != null) {
        alert(dm.name, "Difficulty: " + dm.difficulty + ", zone at 12, 3: " + dm.get_zone(12, 3, 0));
    }
    else alert("Error", join(errors, "\n"));
}
```
