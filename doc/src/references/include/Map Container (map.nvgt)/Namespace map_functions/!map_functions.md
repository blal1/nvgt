# map_functions Namespace

Contains functions that are callable from within map scripts.

## Overview

The `map_functions` namespace provides the API available to map scripts when they are executed. These functions allow map scripts to define tiles, zones, and use randomization for procedural generation.

You can extend this namespace in your own code to add custom functions that map scripts can use.

## Functions

* get_map: Property that returns the currently loading map
* tile: Add a tile area to the map
* zone: Add a zone area to the map
* tile_at: Query the tile type at a position
* zone_at: Query the zone text at a position
* seed: Seed the random number generator
* r: Generate a random integer in a range
* choice: Pick a random item from an array

## Default Functions

```nvgt
namespace map_functions {
    map@ get_map() property;
    void tile(float minx, float maxx, float miny, float maxy, float minz, float maxz, const string&in type);
    void zone(float minx, float maxx, float miny, float maxy, float minz, float maxz, const string&in text);
    string tile_at(float x, float y, float z);
    string zone_at(float x, float y, float z);
    void seed(uint seed = random_seed());
    int r(int min, int max);
    string choice(string[]@ choices);
}
```

## Extending the Namespace

You can add your own functions to this namespace that will be available in map scripts:

```nvgt
#include "map.nvgt"

// Add custom functions for map scripts
namespace map_functions {
    void spawn_point(float x, float y, float z, const string&in team) {
        zone(x - 2, x + 2, y - 2, y + 2, z, z, "spawn_" + team);
    }
    
    // Walls are 4 tiles high.
    void wall(float x1, float y1, float x2, float y2, float z) {
        tile(x1, x2, y1, y2, z, z + 3, "wall");
    }
}

void main() {
    string map_code = """
        void map() {
            tile(0, 100, 0, 100, 0, 0, "floor");
            wall(0, 0, 100, 0, 0); // South wall
            wall(0, 100, 100, 100, 0); // North wall
            spawn_point(10, 50, 0, "blue");
            spawn_point(90, 50, 0, "red");
        }
    """;
    
    string[] err;
    map@ m = load_map(map_code, true, null, err);
    
    if (@m != null) {
        alert("Map loaded", "Blue spawn: " + m.get_zone(10, 50, 0));
    }
}
```

## Remarks

The `get_map` property provides access to the map object currently being loaded. This allows the functions you add to access custom properties or methods if you've extended the map class. It is not available in the map scripts themselves.

All functions in this namespace except `get_map` are automatically imported into map scripts by the map loader. Only types known to the map script may appear in their signatures, so no classes of your game.

Inside map scripts, the functions are called without the name of the namespace. The minimum and maximum of `r` are both included. Call `seed` with a fixed number to get the same random choices each time the map is loaded. The random numbers come from the `rng` property of the map, which each map has for itself.
