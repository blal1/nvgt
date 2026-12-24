# Map Container (map.nvgt)

This include provides a high-level, subscripting-oriented 3D map implementation. It allows you to load map data from AngelScript code and even to compile maps to bytecode, so that they can be distributed without their source code.

**Important:** This include is not among the ones shipped in the include directory of NVGT. It is located at `extra/includes/map.nvgt` in NVGT's source repository. Copy the file to the folder of your project, and the examples on these pages will work as they are.

## Overview

The map system consists of several key components:

- **map class**: A high-level wrapper around NVGT's built-in `coordinate_map` that provides simple tile and zone management
- **map_loader class**: Handles loading map scripts (source code or bytecode) and compiling maps
- **map_functions namespace**: Contains functions that are callable from within map scripts
- **Global functions**: `load_map()` and `compile_map()` for convenient map loading

## How It Works

Maps are defined as AngelScript code with a `void map()` function. Inside this function, you use helper functions like `tile()` and `zone()` to define areas. The map loader compiles this code as a script of its own and executes it, populating a `map` object with the defined areas. The code of the map can use the functions of the `map_functions` namespace and the basic parts of NVGT such as strings, arrays and math, but not the rest of your game, nor anything that reaches the outside such as files, sounds or alert(). It can still run forever, though, if its author writes an endless loop.

If an area is added where there is one already, the later one is on top.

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

You can inherit from the `map` class to add custom functionality, and extend the `map_functions` namespace to add new functions available in map scripts. Such functions are part of your game, so they may do anything, and `map` in them is the map being loaded:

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

You can compile map source code to bytecode, which skips the compilation when the map is loaded and hides the source from players.

**Warning:** only load bytecode that you have made yourself. Bytecode is not checked before it runs, so damaged or malicious data can crash the game or worse. Even passing the source code of a map with `allow_compilation` set to false crashes the program instead of returning an error. If players exchange maps, send the source code, or verify that the bytecode is authentic before you load it. Bytecode may also stop working with another version of NVGT, or after you have changed the functions in the `map_functions` namespace, so keep the source.

Here is how it is done:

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
    if (@m == null) alert("Error", join(errors, "\n"));
    else alert("Success", "The map loaded from bytecode has " + m.get_tile(1, 1, 0) + " at 1, 1");
}
```

## See Also

- coordinate_map (NVGT built-in): The underlying data structure used by this include
