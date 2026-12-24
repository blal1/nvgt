# get_tile

Returns the tile type at the specified coordinates.

```nvgt
string map::get_tile(float x, float y, float z);
```

## Arguments

- float x: The X coordinate to query
- float y: The Y coordinate to query
- float z: The Z coordinate to query

## Returns

string: The tile type at the specified position, or an empty string if no tile exists there.

## Remarks

This method queries the map for tile data (areas added with `MAP_TILE` flag or via `add_tile()`). If multiple tiles overlap at the queried position, the most recently added tile is returned.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    // Create terrain layers
    m.add_tile(0, 100, 0, 100, 0, 0, "dirt");
    m.add_tile(0, 100, 0, 100, 1, 1, "grass");  // Grass one level above
    m.add_tile(20, 30, 20, 30, 0, 1, "water");  // A small pond
    
    // Check different elevations
    string ground = m.get_tile(50, 50, 0);   // "dirt"
    string surface = m.get_tile(50, 50, 1);  // "grass"
    string pond = m.get_tile(25, 25, 0);     // "water"
    
    alert("Terrain", "Ground: " + ground + "\nSurface: " + surface + "\nPond: " + pond);
}
```
