# add_zone

Adds a zone area to the map with the specified bounds and text.

```nvgt
void map::add_zone(float minx, float maxx, float miny, float maxy, float minz, float maxz, const string&in text);
```

## Arguments

- float minx: The minimum X coordinate
- float maxx: The maximum X coordinate
- float miny: The minimum Y coordinate
- float maxy: The maximum Y coordinate
- float minz: The minimum Z coordinate
- float maxz: The maximum Z coordinate
- const string&in text: The zone identifier or description

## Remarks

Zones represent named regions in your game world for gameplay logic. Unlike tiles which describe surface types, zones are typically used for things like spawn areas, danger zones, quest locations, or region announcements.

This method is a convenience wrapper around `add_area()` that automatically uses the `MAP_ZONE` flag.

Zones and tiles are looked up separately, so a position can have both a tile type and a zone.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    // Set up terrain
    m.add_tile(0, 200, 0, 200, 0, 0, "grass");
    
    // Define gameplay zones
    m.add_zone(0, 50, 0, 50, 0, 0, "player_spawn");
    m.add_zone(150, 200, 150, 200, 0, 0, "enemy_spawn");
    m.add_zone(90, 110, 90, 110, 0, 0, "treasure_room");
    
    // Check player position
    float px = 25, py = 25;
    string zone = m.get_zone(px, py, 0);
    
    if (zone == "player_spawn") {
        alert("Welcome", "You are at the starting area.");
    }
}
```
