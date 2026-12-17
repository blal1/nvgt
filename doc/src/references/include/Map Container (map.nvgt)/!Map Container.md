# Map Container (map.nvgt)

This include provides a high-level, subscripting-oriented 3D map implementation. It allows you to load map data from AngelScript code and even compile maps to bytecode for transfer over the network.

**Important:** This include is located in `nvgt_extra/includes/map.nvgt`, not in NVGT's standard `release/include/` directory. You must have the `nvgt_extra` repository or copy this file to your project to use it.

## Overview

The map system consists of several key components:

- **map class**: A high-level wrapper around NVGT's built-in `coordinate_map` that provides simple tile and zone management
- **map_loader class**: Handles loading map scripts (source code or bytecode) and compiling maps
- **map_functions namespace**: Contains functions that are callable from within map scripts
- **Global functions**: `load_map()` and `compile_map()` for convenient map loading

## How It Works

Maps are defined as AngelScript code with a `void map()` function. Inside this function, you use helper functions like `tile()` and `zone()` to define areas. The map loader compiles and executes this code in a sandboxed environment, populating a `map` object with the defined areas.

## Example

```nvgt
#include "map.nvgt"

void main() {
    // Define a simple map using inline code
    string map_code = """
        void map() {
            tile(0, 10, 0, 10, 0, 0, "grass");
            tile(11, 20, 0, 10, 0, 0, "water");
            zone(5, 15, 0, 10, 0, 0, "spawn area");
        }
    """;
    
    // Load the map
    string[] errors;
    map@ m = load_map(map_code, true, null, errors);
    
    if (@m == null) {
        alert("Error", "Failed to load map: " + join(errors, "\n"));
        return;
    }
    
    // Query tiles and zones
    string tile_type = m.get_tile(5, 5, 0);  // Returns "grass"
    string zone_text = m.get_zone(10, 5, 0); // Returns "spawn area"
    
    alert("Tile at (5,5,0)", tile_type);
    alert("Zone at (10,5,0)", zone_text);
}
```

## Extending the Map System

You can inherit from the `map` class to add custom functionality, and extend the `map_functions` namespace to add new functions available in map scripts:

```nvgt
#include "map.nvgt"

// Custom map class with a description
class my_map : map {
    string description;
}

// Register a new function for map scripts
namespace map_functions {
    void set_description(const string&in desc) {
        cast<my_map@>(map).description = desc;
    }
}

void main() {
    string map_code = """
        void map() {
            set_description("A beautiful meadow");
            tile(0, 50, 0, 50, 0, 0, "grass");
        }
    """;
    
    string[] errors;
    my_map@ m = cast<my_map@>(load_map(map_code, true, my_map(), errors));
    
    if (@m != null) {
        alert(m.description, m.get_tile(25, 25, 0));
    }
}
```

## Compiling Maps for Distribution

You can compile map source code to bytecode for faster loading and distribution:

```nvgt
#include "map.nvgt"

void main() {
    string map_code = """
        void map() {
            tile(0, 100, 0, 100, 0, 0, "stone");
        }
    """;
    
    string[] errors;
    string bytecode = compile_map(map_code, false, errors);
    
    if (bytecode.empty()) {
        alert("Error", "Compilation failed: " + join(errors, "\n"));
        return;
    }
    
    // The bytecode can be saved to a file or sent over a network
    // Load from bytecode by passing allow_compilation=false
    map@ m = load_map(bytecode, false, null, errors);
    alert("Success", "Map loaded from bytecode!");
}
```

## See Also

- coordinate_map (NVGT built-in): The underlying data structure used by this include
