# Operator Precedence and CLI Reference

This appendix covers AngelScript operator precedence rules and the NVGT command line interface options.

## Operator Precedence

Operators in AngelScript (and thus NVGT) are evaluated according to the following precedence rules, from highest (evaluated first) to lowest (evaluated last). Operators at the same level are evaluated left to right, except for assignment operators which are right to left.

### Precedence Table

| Precedence | Operator(s) | Description | Associativity |
|------------|-------------|-------------|---------------|
| 1 (highest) | `()` `[]` `.` `::` | Parentheses, subscript, member access, scope resolution | Left to right |
| 2 | `!` `not` `~` `-` (unary) `+` (unary) `++` `--` `@` | Logical NOT, bitwise NOT, unary minus/plus, increment/decrement, handle-of | Right to left |
| 3 | `**` | Exponentiation | Right to left |
| 4 | `*` `/` `%` | Multiplication, division, modulo | Left to right |
| 5 | `+` `-` | Addition, subtraction | Left to right |
| 6 | `<<` `>>` `>>>` | Bitwise shift left, shift right, arithmetic shift right | Left to right |
| 7 | `&` | Bitwise AND | Left to right |
| 8 | `^` | Bitwise XOR | Left to right |
| 9 | `\|` | Bitwise OR | Left to right |
| 10 | `<` `<=` `>` `>=` | Relational comparisons | Left to right |
| 11 | `==` `!=` `is` `!is` | Equality, identity | Left to right |
| 12 | `and` `&&` | Logical AND | Left to right |
| 13 | `or` `\|\|` | Logical OR | Left to right |
| 14 | `? :` | Ternary conditional | Right to left |
| 15 (lowest) | `=` `+=` `-=` `*=` `/=` `%=` `**=` `&=` `\|=` `^=` `<<=` `>>=` `>>>=` | Assignment operators | Right to left |

### Notes on Operators

**Logical vs Bitwise:** The keywords `and`/`or`/`not` are equivalent to `&&`/`||`/`!` for readability. Use logical operators for boolean conditions and bitwise operators (`&`/`|`/`~`) for bit manipulation.

**Short-circuit evaluation:** Logical `and` and `or` use short-circuit evaluation: the right operand is not evaluated if the left operand determines the result.

**Exponentiation:** Unlike many languages, AngelScript has a built-in exponentiation operator `**`, so `2 ** 3` equals 8.

**Identity operators:** `is` and `!is` test whether two handles refer to the same object instance, not whether two objects have equal values.

### Example

```NVGT
void main() {
    // Precedence demonstration
    int a = 2 + 3 * 4;        // 14, not 20 (multiplication first)
    int b = (2 + 3) * 4;      // 20 (parentheses override)
    
    // Exponentiation has high precedence
    int c = 2 ** 3 * 4;       // 32 (8 * 4)
    int d = 2 ** (3 * 4);     // 4096 (2^12)
    
    // Bitwise vs logical
    bool x = true or false and false;   // true (and evaluated first)
    bool y = (true or false) and false; // false
    
    // Assignment is right-to-left
    int e, f, g;
    e = f = g = 5;  // All set to 5
    
    // Ternary operator
    int max = (a > b) ? a : b;
    
    alert("Results", "a=" + a + ", b=" + b + ", c=" + c + ", d=" + d);
}
```

## NVGT Command Line Interface

The NVGT compiler and runtime accept various command line options for running and compiling scripts.

### Basic Usage

```
nvgt [options] script.nvgt [-- arg1 arg2 ...]
```

The double dash (`--`) separates NVGT options from arguments passed to your script.

### Command Line Options

| Short | Long | Description |
|-------|------|-------------|
| `-c` | `--compile` | Compile script in release mode |
| `-C` | `--compile-debug` | Compile script in debug mode |
| `-p <platform>` | `--platform=<platform>` | Target platform (auto, windows, linux, mac, android, ios) |
| `-q` | `--quiet` | Do not output anything upon successful compilation |
| `-Q` | `--silent` | Do not output anything; check exit code for status |
| `-d` | `--debug` | Run with the AngelScript debugger |
| `-w <level>` | `--warnings=<level>` | Warning level: 0=ignore (default), 1=print, 2=treat as error |
| `-a <path>` | `--asset=<path>` | Bundle an asset (repeatable) |
| `-A <path>` | `--asset-document=<path>` | Bundle a document asset (repeatable) |
| `-i <script>` | `--include=<script>` | Include an additional script (repeatable) |
| `-I <dir>` | `--include-directory=<dir>` | Add include search directory (repeatable) |
| `-s <name=value>` | `--set=<name=value>` | Set a configuration property (repeatable) |
| `-S <path>` | `--settings=<path>` | Load configuration from file (repeatable) |
| `-P [path]` | `--generate-predefined[=path]` | Generate an `as.predefined` file for IDE / VS Code code completion |
| | `--callbacks` | Run script in modern SDL3 callback mode (`app_init`/`app_iterate`/`app_event`/`app_quit`) |
| | `--legacy` | Run script in legacy `main()` mode |
| `-V` | `--version` | Print version information and exit |
| `-h` | `--help` | Display help and exit |

### Running Scripts

To run a script directly:

```
nvgt mygame.nvgt
```

To pass arguments to your script:

```
nvgt mygame.nvgt -- --level 5 --difficulty hard
```

Your script receives these arguments via the `ARGS` array and `COMMAND_LINE` string.

### Compiling Scripts

Compile for release (optimized, no debug symbols):

```
nvgt -c mygame.nvgt
```

Compile for debug (includes debug symbols):

```
nvgt -C mygame.nvgt
```

Cross-compile for a specific platform:

```
nvgt -c -p linux mygame.nvgt
nvgt -c --platform=mac mygame.nvgt
```

Available platforms:
* `auto` - Detect based on current system (default)
* `windows` - Windows executable
* `linux` - Linux executable
* `mac` - macOS application
* `android` - Android APK
* `ios` - iOS application

### Bundling Assets

Include assets in the compiled executable:

```
nvgt -c -a sounds/footstep.ogg -a sounds/music.ogg mygame.nvgt
```

Include document assets (placed alongside executable on extraction):

```
nvgt -c -A readme.txt -A license.txt mygame.nvgt
```

Alternatively, use `#pragma asset` and `#pragma document` directives in your script.

### Warning Levels

Control how compiler warnings are handled:

```
nvgt -w 0 mygame.nvgt  # Ignore warnings (default)
nvgt -w 1 mygame.nvgt  # Print warnings
nvgt -w 2 mygame.nvgt  # Treat warnings as errors
```

### Configuration Files

NVGT automatically loads configuration from files named after your script:

* `mygame.properties`
* `mygame.ini`
* `mygame.json`

You can also load additional configuration:

```
nvgt -S custom_config.properties mygame.nvgt
```

Or set individual properties:

```
nvgt -s build.windows_bundle=0 -c mygame.nvgt
```

### Configuration via .nvgtrc

Place a `.nvgtrc` file (INI format) in your script's directory or any parent directory. NVGT searches upward from the script location and loads the first `.nvgtrc` it finds.

### UI Launcher

If NVGT is launched without command line arguments and without a terminal (for example, by double-clicking the executable on Windows), it displays a graphical menu allowing you to:

* Run a script
* Compile a script in release mode
* Compile a script in debug mode
* View version information
* View command line options
* Visit nvgt.dev

### Exit Codes

NVGT returns standard exit codes:

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | General error |
| 64 | Usage error (bad command line) |

For silent mode (`-Q`), check the exit code to determine success or failure.

### Accessing Arguments in Scripts

```NVGT
void main() {
    // COMMAND_LINE contains all arguments as one string
    alert("Command Line", COMMAND_LINE);
    
    // ARGS is an array of individual arguments
    for (uint i = 0; i < ARGS.length(); i++) {
        alert("Argument " + i, ARGS[i]);
    }
}
```

### Example: Complete Build Script

```
# Development run
nvgt mygame.nvgt

# Run with debugger
nvgt -d mygame.nvgt

# Release build with assets
nvgt -c -q -a data/sounds.dat -A readme.txt -A changelog.txt mygame.nvgt

# Cross-compile for Linux
nvgt -c -p linux mygame.nvgt

# Strict compilation (warnings as errors)
nvgt -c -w 2 mygame.nvgt
```

## Debug vs Release Builds

### Debug Mode (`-C`)

* Includes debug symbols
* Slower execution
* Better error messages with line numbers
* Suitable for development and testing

### Release Mode (`-c`)

* Optimized for performance
* Smaller executable size
* Stripped debug information
* Suitable for distribution

### Recommendation

Always test your release builds before distribution. Debug and release modes can occasionally behave differently due to timing variations and optimization effects.
