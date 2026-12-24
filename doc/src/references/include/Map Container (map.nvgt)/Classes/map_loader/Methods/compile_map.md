# compile_map

Compiles map source code to bytecode.

```nvgt
string map_loader::compile_map(const string&in data, bool strip_debug = false, string[]@ err = null);
```

## Arguments

- const string&in data: The map source code to compile
- bool strip_debug: If true, removes debug information from the bytecode (default: false)
- string[]@ err: Optional array to receive error messages

## Returns

string: The compiled bytecode, or an empty string if compilation failed.

## Remarks

Compiling maps to bytecode offers several advantages:

- **Loading**: the compilation is skipped when the map is loaded
- **Distribution**: You can distribute maps without exposing the source code

Bytecode is not checked when it is loaded, so never load any from a source you don't trust, see the introduction to this include.

The `strip_debug` parameter removes debug information like line numbers and variable names. This reduces the size but makes debugging more difficult. Use it for production builds.

## Example

```nvgt
#include "map.nvgt"

void main() {
    map_loader loader;
    string[] errors;
    
    string source = """
        void map() {
            seed(12345);
            for (int x = 0; x < 100; x += 10) {
                for (int y = 0; y < 100; y += 10) {
                    tile(x, x + 9, y, y + 9, 0, 0, choice({"grass", "dirt", "sand"}));
                }
            }
        }
    """;
    
    // Compile with debug info
    string debug_bytecode = loader.compile_map(source, false, errors);
    
    // Compile without debug info (smaller)
    string release_bytecode = loader.compile_map(source, true, errors);
    
    if (debug_bytecode.empty() || release_bytecode.empty()) {
        alert("Compile Error", join(errors, "\n"));
        return;
    }
    
    alert("Sizes", "Debug: " + debug_bytecode.length() + " bytes\nRelease: " + release_bytecode.length() + " bytes");
}
```
