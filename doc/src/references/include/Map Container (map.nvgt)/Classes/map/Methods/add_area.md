# add_area

Adds an area to the map with the specified bounds, data, and flags.

```nvgt
void map::add_area(const vector&in min, const vector&in max, const string&in data, int64 flags);
```

## Arguments

- const vector&in min: The minimum corner of the area's bounding box
- const vector&in max: The maximum corner of the area's bounding box
- const string&in data: The data string associated with this area
- int64 flags: Flags identifying the area type (use `MAP_TILE` or `MAP_ZONE`). For types of your own, use the bits above these, starting with `1 << 2`

## Remarks

This is the low-level method for adding areas to the map. It directly calls the underlying `coordinate_map.add_area()` with appropriate parameters, automatically incrementing the priority counter.

For most use cases, prefer using `add_tile()` or `add_zone()` which provide a more convenient interface.

The priority counter ensures that areas added later will be returned when querying overlapping regions.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map m;
    
    // Add a custom area using vectors
    vector corner1(0, 0, 0);
    vector corner2(50, 50, 10);
    m.add_area(corner1, corner2, "building", MAP_TILE);
    
    // Query it
    string result = m.get_area_data(vector(25, 25, 5), MAP_TILE);
    alert("Area data", result);  // Shows "building"
}
```
