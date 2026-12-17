# map_flags

Flags used to identify the type of area in the map.

```nvgt
enum map_flags {
    MAP_TILE = 1 << 0,
    MAP_ZONE = 1 << 1
}
```

## Values

- **MAP_TILE** (1): Identifies an area as a tile (walkable surface type)
- **MAP_ZONE** (2): Identifies an area as a zone (named region for gameplay logic)

## Remarks

These flags are used internally by the `map` class when calling `add_area()` to distinguish between tiles and zones. When querying the map with `get_area_data()`, you pass the appropriate flag to filter results.

You can also use these flags directly with the underlying `coordinate_map` if you need more control over area types.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    // Add areas using the enum flags directly
    m.add_area(vector(0, 0, 0), vector(10, 10, 0), "grass", MAP_TILE);
    m.add_area(vector(0, 0, 0), vector(5, 5, 0), "safe zone", MAP_ZONE);
    
    // Query with specific flags
    string tile = m.get_area_data(vector(2, 2, 0), MAP_TILE);
    string zone = m.get_area_data(vector(2, 2, 0), MAP_ZONE);
    
    alert("Results", "Tile: " + tile + ", Zone: " + zone);
}
```
