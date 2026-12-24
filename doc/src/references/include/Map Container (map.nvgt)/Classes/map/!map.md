# map

A high-level 3D map class that wraps NVGT's built-in `coordinate_map` for easy tile and zone management.

```nvgt
class map {
    coordinate_map impl;
    int priority_counter = 0;
    random_pcg rng;
    
    void add_area(const vector&in min, const vector&in max, const string&in data, int64 flags);
    void add_tile(float minx, float maxx, float miny, float maxy, float minz, float maxz, const string&in type);
    void add_zone(float minx, float maxx, float miny, float maxy, float minz, float maxz, const string&in text);
    string get_area_data(const vector&in point, int64 flags);
    string get_tile(float x, float y, float z);
    string get_zone(float x, float y, float z);
}
```

## Overview

The `map` class provides a simplified interface for creating and querying 3D game maps. It uses NVGT's native `coordinate_map` internally but exposes a friendlier API focused on two concepts:

- **Tiles**: Represent walkable surface types (grass, water, concrete, etc.)
- **Zones**: Represent named regions for gameplay logic (spawn areas, danger zones, etc.)

## Properties

* coordinate_map impl: The underlying coordinate map instance
* int priority_counter: Auto-incrementing counter for area priority
* random_pcg rng: Random number generator for map scripts

## Methods

* add_area: Add an area with custom flags
* add_tile: Add a tile area
* add_zone: Add a zone area
* get_area_data: Query area data at a point with specific flags
* get_tile: Get the tile type at a point
* get_zone: Get the zone text at a point

## Remarks

This class can be inherited to add custom functionality. When extending the map class, you can also extend the `map_functions` namespace to add new functions available within map scripts.

The `priority_counter` property is automatically incremented each time an area is added, ensuring that areas added later take precedence when overlapping.

For anything the class doesn't offer, such as finding all areas near the player or removing an area, use the methods of `impl`, for example `m.impl.get_areas(x, y, z, 1)`.

## Example

```nvgt
#pragma console
#include "map.nvgt"

void main() {
    map m;
    
    // Build a simple map
    m.add_tile(0, 100, 0, 100, 0, 0, "grass");
    m.add_tile(50, 60, 50, 60, 0, 0, "water");  // Pond in the middle
    m.add_zone(45, 65, 45, 65, 0, 0, "fishing spot");
    
    // Query the map
    for (int x = 0; x <= 100; x += 25) {
        string tile = m.get_tile(x, 50, 0);
        string zone = m.get_zone(x, 50, 0);
        string info = "(" + x + ", 50): " + tile;
        if (!zone.empty()) info += " [" + zone + "]";
        println(info);
    }
}
```
