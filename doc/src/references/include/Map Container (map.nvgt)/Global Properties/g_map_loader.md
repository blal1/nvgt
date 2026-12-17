# g_map_loader

The default global map loader instance.

```nvgt
map_loader@ g_map_loader;
```

## Remarks

This is the default `map_loader` instance used by the global `load_map()` and `compile_map()` functions.

You can replace this with your own `map_loader` instance if you need to customize the loading behavior (such as using a custom map factory or different header code) while still using the global convenience functions.

## Example

```nvgt
#include "map.nvgt"

class custom_map : map {
    string author;
}

void main() {
    // Create a custom map loader
    map_loader custom_loader;
    @custom_loader.map_factory = function() { return custom_map(); };
    custom_loader.map_header_code = """
        void author(const string&in name) {
            cast<custom_map@>(map).author = name;
        }
    """;
    
    // Replace the default global loader
    @g_map_loader = custom_loader;
    
    // Now global load_map uses our custom loader
    string[] err;
    custom_map@ m = cast<custom_map@>(load_map("""
        void map() {
            author("John Doe");
            tile(0, 10, 0, 10, 0, 0, "test");
        }
    """, true, null, err));
    
    if (@m != null) {
        alert("Author", m.author);
    }
}
```
