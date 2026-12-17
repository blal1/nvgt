# add_tile

Adds a tile area to the map with the specified bounds and type.

```nvgt
void map::add_tile(float minx, float maxx, float miny, float maxy, float minz, float maxz, const string&in type);
```

## Arguments

- float minx: The minimum X coordinate
- float maxx: The maximum X coordinate
- float miny: The minimum Y coordinate
- float maxy: The maximum Y coordinate
- float minz: The minimum Z coordinate
- float maxz: The maximum Z coordinate
- const string&in type: The tile type identifier (e.g., "grass", "water", "concrete")

## Remarks

Tiles represent walkable surface types in your game world. This method is a convenience wrapper around `add_area()` that automatically uses the `MAP_TILE` flag.

Tiles added later will override earlier tiles when their areas overlap, allowing you to easily create features like ponds on grass or paths through forests.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    // Create a grassy field
    m.add_tile(0, 100, 0, 100, 0, 0, "grass");
    
    // Add a river running through it
    m.add_tile(40, 60, 0, 100, 0, 0, "water");
    
    // Add a bridge over the river
    m.add_tile(45, 55, 45, 55, 0, 0, "wood");
    
    // Query different positions
    alert("At (25, 50)", m.get_tile(25, 50, 0));  // "grass"
    alert("At (50, 25)", m.get_tile(50, 25, 0));  // "water"
    alert("At (50, 50)", m.get_tile(50, 50, 0));  // "wood"
}
```
