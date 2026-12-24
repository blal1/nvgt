# get_zone

Returns the zone text at the specified coordinates.

```nvgt
string map::get_zone(float x, float y, float z);
```

## Arguments

- float x: The X coordinate to query
- float y: The Y coordinate to query
- float z: The Z coordinate to query

## Returns

string: The zone text at the specified position, or an empty string if no zone exists there.

## Remarks

This method queries the map for zone data (areas added with `MAP_ZONE` flag or via `add_zone()`). If multiple zones overlap at the queried position, the most recently added zone is returned.

Zones are stored separately from tiles, so a position can have both a tile type and a zone simultaneously.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    // Define the terrain
    m.add_tile(0, 100, 0, 100, 0, 0, "forest");
    
    // Define zones for different areas
    m.add_zone(0, 30, 0, 30, 0, 0, "starting_area");
    m.add_zone(70, 100, 70, 100, 0, 0, "boss_arena");
    m.add_zone(40, 60, 40, 60, 0, 0, "safe_haven");
    
    // Simulate player movement
    float player_x = 50, player_y = 50;
    string current_zone = m.get_zone(player_x, player_y, 0);
    
    if (!current_zone.empty()) {
        if (current_zone == "safe_haven") {
            alert("Zone", "You feel safe here. Enemies cannot enter.");
        } else if (current_zone == "boss_arena") {
            alert("Zone", "A powerful presence fills the air...");
        }
    }
}
```
