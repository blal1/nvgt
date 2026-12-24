# get_area_data

Retrieves the data string for an area at the specified point with matching flags.

```nvgt
string map::get_area_data(const vector&in point, int64 flags);
```

## Arguments

- const vector&in point: The point to query
- int64 flags: The flags to filter by (use `MAP_TILE` or `MAP_ZONE`). If several bits are given, an area must have all of them

## Returns

string: The data string of the matching area, or an empty string if no area matches.

## Remarks

This is the low-level query method that allows you to specify which type of area to look for. For most use cases, prefer using `get_tile()` or `get_zone()` which provide a more convenient interface.

When multiple areas of the same type overlap at a point, the one with the highest priority (most recently added) is returned.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    m.add_tile(0, 100, 0, 100, 0, 0, "stone");
    m.add_zone(0, 100, 0, 100, 0, 0, "dungeon");
    
    vector pos(50, 50, 0);
    
    // Query using the low-level method with vectors
    string tile_data = m.get_area_data(pos, MAP_TILE);
    string zone_data = m.get_area_data(pos, MAP_ZONE);
    
    alert("Query Results", "Tile: " + tile_data + "\nZone: " + zone_data);
}
```
