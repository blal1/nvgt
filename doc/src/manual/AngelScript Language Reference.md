# AngelScript Language Reference

This comprehensive guide covers the AngelScript programming language as implemented in NVGT. AngelScript is a statically typed scripting language with syntax similar to C++ but designed to be easier to learn and use. This reference will give you a thorough understanding of the language features available for creating NVGT games.

## Comments

Comments allow you to add notes and explanations to your code. NVGT ignores comments during execution.

### Single-Line Comments

Use two forward slashes to comment out the remainder of a line:

```NVGT
// This is a single-line comment
int health = 100; // This comment explains the variable
```

### Multi-Line Comments

Use `/*` to begin and `*/` to end a block comment that can span multiple lines:

```NVGT
/*
This is a multi-line comment.
It can span as many lines as needed.
Useful for detailed explanations or temporarily disabling code.
*/
```

## Identifiers

Identifiers are names you give to variables, functions, classes, and other elements. Valid identifiers:

* Must start with a letter (a-z, A-Z) or underscore (_)
* Can contain letters, numbers (0-9), and underscores
* Are case-sensitive (`health` and `Health` are different)
* Cannot be reserved keywords

```NVGT
int player_health;    // Valid
int _privateVar;      // Valid
int score2;           // Valid
// int 2score;        // Invalid - cannot start with a number
// int my-var;        // Invalid - hyphens not allowed
```

## Primitive Types

NVGT provides several built-in primitive types for storing data.

### Integer Types

Integers store whole numbers without decimal points. NVGT supports both signed and unsigned integers of various sizes:

| Type | Size | Range |
|------|------|-------|
| `int8` | 8-bit | -128 to 127 |
| `int16` | 16-bit | -32,768 to 32,767 |
| `int32` or `int` | 32-bit | -2,147,483,648 to 2,147,483,647 |
| `int64` | 64-bit | -9,223,372,036,854,775,808 to 9,223,372,036,854,775,807 |
| `uint8` | 8-bit | 0 to 255 |
| `uint16` | 16-bit | 0 to 65,535 |
| `uint32` or `uint` | 32-bit | 0 to 4,294,967,295 |
| `uint64` | 64-bit | 0 to 18,446,744,073,709,551,615 |

```NVGT
int score = 1000;
int64 big_number = 9223372036854775807;
uint8 byte_value = 255;
```

### Floating-Point Types

Floating-point types store numbers with decimal points:

| Type | Size | Description |
|------|------|-------------|
| `float` | 32-bit | Single precision, ~7 significant digits |
| `double` | 64-bit | Double precision, ~15 significant digits |

```NVGT
float speed = 3.14159f;
double precise_value = 3.141592653589793;
```

### Boolean Type

The `bool` type stores true or false values:

```NVGT
bool is_alive = true;
bool game_over = false;

// Booleans are commonly used in conditions
if (is_alive) {
    // Player is still alive
}
```

## Strings

Strings store sequences of characters (text). In NVGT, strings are objects with many useful methods.

### String Literals

```NVGT
string name = "John Doe";
string greeting = "Hello, " + name + "!"; // Concatenation
```

### Escape Characters

Use backslash to include special characters:

| Sequence | Meaning |
|----------|---------|
| `\\` | Backslash |
| `\"` | Double quote |
| `\n` | Newline |
| `\r` | Carriage return |
| `\t` | Tab |

```NVGT
string path = "C:\\games\\my_game";
string message = "He said, \"Hello!\"";
string multiline = "Line one\nLine two";
```

### String Methods

Strings have many useful methods:

```NVGT
string text = "Hello World";

int len = text.length();              // 11
string lower = text.lower();          // "hello world"
string upper = text.upper();          // "HELLO WORLD"
bool found = text.find("World") >= 0; // true

// Substring and slicing
string sub = text.substr(0, 5);       // "Hello"
string slice = text.slice(6, 11);     // "World"

// Splitting
string data = "apple,banana,cherry";
string[] parts = data.split(",");     // ["apple", "banana", "cherry"]

// Replacing
string replaced = text.replace("World", "NVGT"); // "Hello NVGT"
```

## Enumerations

Enums define a set of named integer constants, making code more readable:

```NVGT
enum Direction {
    NORTH,      // 0
    EAST,       // 1
    SOUTH,      // 2
    WEST        // 3
}

enum Weapon {
    FIST = 0,
    SWORD = 10,
    BOW = 20,
    GUN = 50
}

void main() {
    Direction facing = NORTH;
    Weapon current = SWORD;
    
    if (facing == NORTH) {
        // Player is facing north
    }
}
```

Enums must be defined at the global scope (outside of functions).

## Arrays

Arrays store ordered collections of values of the same type.

### Declaring and Initializing Arrays

```NVGT
// Declare with initial size
int[] scores(10);               // Array of 10 integers
string[] names(5);              // Array of 5 strings

// Initialize with values
int[] primes = {2, 3, 5, 7, 11, 13};
string[] colors = {"red", "green", "blue"};

// Empty array
int[] empty_array;
```

### Accessing Elements

Array indices start at 0:

```NVGT
int[] numbers = {10, 20, 30, 40, 50};
int first = numbers[0];         // 10
int third = numbers[2];         // 30
numbers[4] = 100;               // Change last element
```

### Array Methods

```NVGT
int[] data = {1, 2, 3};

uint size = data.length();      // 3
data.insert_last(4);            // Add to end: {1, 2, 3, 4}
data.insert_at(0, 0);           // Insert at beginning: {0, 1, 2, 3, 4}
data.remove_at(2);              // Remove index 2
data.remove_last();             // Remove last element
data.resize(10);                // Change size
data.reserve(100);              // Pre-allocate memory for performance
data.reverse();                 // Reverse order
data.sort_ascending();          // Sort ascending
data.sort_descending();         // Sort descending
bool empty = data.is_empty();   // Check if empty
```

### Multidimensional Arrays

```NVGT
// 2D array (array of arrays)
int[][] grid;
grid.resize(10);
for (int x = 0; x < 10; x++) {
    grid[x].resize(10);
}

// Access elements
grid[5][3] = 42;

// 3D array for a game world
int[][][] world;
world.resize(100);
for (int x = 0; x < 100; x++) {
    world[x].resize(100);
    for (int y = 0; y < 100; y++) {
        world[x][y].resize(10);
    }
}
```

## Dictionaries

Dictionaries store key-value pairs where keys are strings:

```NVGT
dictionary player_data;

// Setting values
player_data.set("name", "Hero");
player_data.set("health", 100);
player_data.set("score", 5000);
player_data.set("alive", true);

// Getting values
string name;
int health;
player_data.get("name", name);
player_data.get("health", health);

// Alternative syntax
player_data["mana"] = 50;

// Checking existence
if (player_data.exists("health")) {
    // Key exists
}

// Deleting
player_data.delete("score");
player_data.delete_all();       // Clear all entries

// Get size
uint count = player_data.get_size();

// Check if empty
bool empty = player_data.is_empty();
```

## Operators

### Arithmetic Operators

| Operator | Description | Example |
|----------|-------------|---------|
| `+` | Addition | `5 + 3` = 8 |
| `-` | Subtraction | `5 - 3` = 2 |
| `*` | Multiplication | `5 * 3` = 15 |
| `/` | Division | `5 / 3` = 1 (integer) |
| `%` | Modulus (remainder) | `5 % 3` = 2 |
| `++` | Increment | `x++` or `++x` |
| `--` | Decrement | `x--` or `--x` |

```NVGT
int x = 10;
x++;            // x is now 11
x += 5;         // x is now 16
x *= 2;         // x is now 32
int remainder = x % 10;  // 2
```

### Comparison Operators

| Operator | Description |
|----------|-------------|
| `==` | Equal to |
| `!=` | Not equal to |
| `<` | Less than |
| `<=` | Less than or equal |
| `>` | Greater than |
| `>=` | Greater than or equal |

```NVGT
int a = 5, b = 10;
bool result1 = (a == b);    // false
bool result2 = (a < b);     // true
bool result3 = (a != b);    // true
```

### Logical Operators

| Operator | Description |
|----------|-------------|
| `&&` or `and` | Logical AND |
| `\|\|` or `or` | Logical OR |
| `!` or `not` | Logical NOT |

```NVGT
bool has_key = true;
bool door_locked = true;

if (has_key and door_locked) {
    // Can unlock the door
}

if (!has_key or !door_locked) {
    // Either don't have key or door is already unlocked
}
```

### Bitwise Operators

| Operator | Description |
|----------|-------------|
| `&` | Bitwise AND |
| `\|` | Bitwise OR |
| `^` | Bitwise XOR |
| `~` | Bitwise NOT |
| `<<` | Left shift |
| `>>` | Right shift |
| `>>>` | Unsigned right shift |

```NVGT
int flags = 0b0101;
flags = flags | 0b0010;     // Set bit: 0b0111
flags = flags & 0b1011;     // Clear bit: 0b0011
bool is_set = (flags & 0b0001) != 0;
```

### Operator Precedence

From highest to lowest precedence:

1. `()` Parentheses
2. `++` `--` `!` `~` `-` (unary)
3. `*` `/` `%`
4. `+` `-`
5. `<<` `>>` `>>>`
6. `<` `<=` `>` `>=`
7. `==` `!=`
8. `&`
9. `^`
10. `|`
11. `&&`
12. `||`
13. `? :` (ternary)
14. `=` `+=` `-=` etc.

## Control Flow

### If/Else Statements

```NVGT
int health = 75;

if (health <= 0) {
    // Player is dead
} else if (health < 25) {
    // Player health is critical
} else if (health < 50) {
    // Player health is low
} else {
    // Player health is okay
}

// Single-line if (braces optional for single statements)
if (health > 0) alive = true;
```

### Ternary Operator

A compact way to write simple if/else:

```NVGT
int health = 50;
string status = (health > 0) ? "alive" : "dead";
```

### Switch Statements

Efficient for checking one variable against many values:

```NVGT
int direction = 1;

switch (direction) {
    case 0:
        // North
        break;
    case 1:
        // East
        break;
    case 2:
        // South
        break;
    case 3:
        // West
        break;
    default:
        // Unknown direction
        break;
}
```

Note: Without `break`, execution falls through to the next case.

### While Loops

Repeat while a condition is true:

```NVGT
int count = 0;
while (count < 10) {
    // This runs 10 times
    count++;
}

// Infinite loop (use break to exit)
while (true) {
    wait(5);
    if (key_pressed(KEY_ESCAPE)) break;
}
```

### Do-While Loops

Always executes at least once:

```NVGT
int attempts = 0;
do {
    attempts++;
    // Try something
} while (attempts < 3 and !success);
```

### For Loops

Compact loop with initialization, condition, and increment:

```NVGT
// Count from 0 to 9
for (int i = 0; i < 10; i++) {
    // i goes from 0 to 9
}

// Count backwards
for (int i = 10; i > 0; i--) {
    // i goes from 10 to 1
}

// Iterate array
int[] numbers = {1, 2, 3, 4, 5};
for (uint i = 0; i < numbers.length(); i++) {
    int value = numbers[i];
}
```

### Break and Continue

```NVGT
// break exits the loop entirely
for (int i = 0; i < 100; i++) {
    if (i == 50) break;  // Stop at 50
}

// continue skips to the next iteration
for (int i = 0; i < 10; i++) {
    if (i % 2 == 0) continue;  // Skip even numbers
    // Only odd numbers reach here
}
```

## Functions

Functions are reusable blocks of code that perform specific tasks.

### Basic Function Definition

```NVGT
void greet() {
    alert("Hello", "Welcome to the game!");
}

int add(int a, int b) {
    return a + b;
}

void main() {
    greet();
    int sum = add(5, 3);  // sum = 8
}
```

### Return Types

* `void` - Function returns nothing
* Any other type - Function must return a value of that type

```NVGT
bool is_positive(int number) {
    return number > 0;
}

string get_greeting(string name) {
    return "Hello, " + name + "!";
}
```

### Default Arguments

```NVGT
void play_sound(string filename, float volume = 0.0, float pan = 0.0) {
    // Use default values if not specified
}

void main() {
    play_sound("explosion.ogg");           // volume=0.0, pan=0.0
    play_sound("explosion.ogg", -10.0);    // pan=0.0
    play_sound("explosion.ogg", -10.0, 1.0);
}
```

### Function Overloading

Multiple functions can share the same name if they have different parameter types:

```NVGT
int add(int a, int b) {
    return a + b;
}

double add(double a, double b) {
    return a + b;
}

string add(string a, string b) {
    return a + b;
}

void main() {
    int i = add(1, 2);           // Calls int version
    double d = add(1.5, 2.5);    // Calls double version
    string s = add("Hello, ", "World"); // Calls string version
}
```

### Reference Parameters (Output Parameters)

Use `&out` to modify variables passed to a function:

```NVGT
void get_position(int &out x, int &out y) {
    x = 100;
    y = 200;
}

void main() {
    int px, py;
    get_position(px, py);
    // px is now 100, py is now 200
}
```

Use `&in` for efficiency when passing large objects without copying:

```NVGT
void process_data(const string &in data) {
    // data is passed by reference, not copied
}
```

### Function Handles (funcdef)

Function handles allow you to store and pass functions as values:

```NVGT
// Define a function signature
funcdef int MathOperation(int, int);

int add(int a, int b) { return a + b; }
int multiply(int a, int b) { return a * b; }

void main() {
    MathOperation@ op = add;
    int result = op(5, 3);  // result = 8
    
    @op = multiply;
    result = op(5, 3);      // result = 15
}
```

### Lambda Functions (Anonymous Functions)

Create functions inline without a name:

```NVGT
funcdef int IntOperation(int);

void main() {
    // Lambda that doubles a number
    IntOperation@ doubler = function(int x) { return x * 2; };
    int result = doubler(5);  // result = 10
}
```

## Classes

Classes define custom types that bundle data (properties) and functionality (methods).

### Basic Class Definition

```NVGT
class Enemy {
    // Properties
    int health;
    int damage;
    string name;
    
    // Constructor
    Enemy() {
        health = 100;
        damage = 10;
        name = "Unknown";
    }
    
    // Constructor with parameters
    Enemy(string enemy_name, int hp, int dmg) {
        name = enemy_name;
        health = hp;
        damage = dmg;
    }
    
    // Destructor
    ~Enemy() {
        // Cleanup code (rarely needed)
    }
    
    // Methods
    void take_damage(int amount) {
        health -= amount;
        if (health < 0) health = 0;
    }
    
    bool is_alive() {
        return health > 0;
    }
    
    void attack(Enemy@ target) {
        target.take_damage(damage);
    }
}

void main() {
    Enemy robot("Robot", 150, 25);
    Enemy player("Hero", 100, 20);
    
    robot.attack(player);
    if (!player.is_alive()) {
        alert("Game Over", "You died!");
    }
}
```

### The `this` Keyword

Inside a class, `this` refers to the current object:

```NVGT
class Player {
    int health;
    
    Player(int health) {
        this.health = health;  // Distinguish parameter from property
    }
    
    void heal(int amount) {
        this.health += amount;
    }
}
```

### Virtual Properties (Getters and Setters)

Control access to properties with get/set methods:

```NVGT
class Character {
    private int m_health;
    private int m_max_health;
    
    int get_health() const property {
        return m_health;
    }
    
    void set_health(int value) property {
        m_health = value;
        if (m_health > m_max_health) m_health = m_max_health;
        if (m_health < 0) m_health = 0;
    }
    
    int get_max_health() const property {
        return m_max_health;
    }
}

void main() {
    Character c;
    c.health = 150;      // Calls set_health
    int h = c.health;    // Calls get_health
}
```

### Inheritance

Create specialized classes based on existing ones:

```NVGT
class Animal {
    string name;
    
    Animal(string n) {
        name = n;
    }
    
    void speak() {
        // Base implementation
    }
}

class Dog : Animal {
    Dog(string n) {
        super(n);  // Call parent constructor
    }
    
    void speak() override {
        screen_reader_speak(name + " barks!", true);
    }
    
    void fetch() {
        screen_reader_speak(name + " fetches the ball!", true);
    }
}

class Cat : Animal {
    Cat(string n) {
        super(n);
    }
    
    void speak() override {
        screen_reader_speak(name + " meows!", true);
    }
}

void main() {
    Dog fido("Fido");
    Cat whiskers("Whiskers");
    
    fido.speak();      // "Fido barks!"
    whiskers.speak();  // "Whiskers meows!"
    fido.fetch();      // "Fido fetches the ball!"
}
```

### Abstract Classes and Methods

Define classes that cannot be instantiated directly:

```NVGT
abstract class Shape {
    abstract float area();
    abstract float perimeter();
}

class Circle : Shape {
    float radius;
    
    Circle(float r) { radius = r; }
    
    float area() override {
        return 3.14159 * radius * radius;
    }
    
    float perimeter() override {
        return 2 * 3.14159 * radius;
    }
}
```

### Final Classes and Methods

Prevent further inheritance or override:

```NVGT
final class SecureClass {
    // Cannot be inherited
}

class Parent {
    final void important_method() {
        // Cannot be overridden
    }
}
```

### Operator Overloading

Define how operators work with your classes:

```NVGT
class Vector2 {
    float x, y;
    
    Vector2(float x = 0, float y = 0) {
        this.x = x;
        this.y = y;
    }
    
    // Addition: v1 + v2
    Vector2 opAdd(const Vector2 &in other) const {
        return Vector2(x + other.x, y + other.y);
    }
    
    // Subtraction: v1 - v2
    Vector2 opSub(const Vector2 &in other) const {
        return Vector2(x - other.x, y - other.y);
    }
    
    // Scalar multiplication: v * 2.0
    Vector2 opMul(float scalar) const {
        return Vector2(x * scalar, y * scalar);
    }
    
    // Equality: v1 == v2
    bool opEquals(const Vector2 &in other) const {
        return x == other.x and y == other.y;
    }
    
    // Comparison: for sorting
    int opCmp(const Vector2 &in other) const {
        float len1 = x*x + y*y;
        float len2 = other.x*other.x + other.y*other.y;
        if (len1 < len2) return -1;
        if (len1 > len2) return 1;
        return 0;
    }
    
    // Index operator: v[0] for x, v[1] for y
    float opIndex(int i) const {
        if (i == 0) return x;
        return y;
    }
}

void main() {
    Vector2 a(3, 4);
    Vector2 b(1, 2);
    
    Vector2 c = a + b;      // (4, 6)
    Vector2 d = a * 2.0;    // (6, 8)
    bool same = (a == b);   // false
}
```

Available operator methods:
* `opAdd`, `opSub`, `opMul`, `opDiv`, `opMod` - Arithmetic
* `opEquals`, `opCmp` - Comparison
* `opIndex` - Array-like access
* `opNeg` - Unary negation
* `opAssign` - Assignment
* `opAddAssign`, `opSubAssign`, etc. - Compound assignment

## Interfaces

Interfaces define contracts that classes must implement:

```NVGT
interface Damageable {
    void take_damage(int amount);
    bool is_destroyed();
}

interface Moveable {
    void move(float dx, float dy);
    float get_x();
    float get_y();
}

class Player : Damageable, Moveable {
    int health = 100;
    float x = 0, y = 0;
    
    void take_damage(int amount) {
        health -= amount;
    }
    
    bool is_destroyed() {
        return health <= 0;
    }
    
    void move(float dx, float dy) {
        x += dx;
        y += dy;
    }
    
    float get_x() { return x; }
    float get_y() { return y; }
}

void damage_something(Damageable@ target, int amount) {
    target.take_damage(amount);
}
```

## Mixin Classes

Mixins provide reusable code that can be mixed into other classes:

```NVGT
mixin class Identifiable {
    private int m_id;
    private static int s_next_id = 0;
    
    void assign_id() {
        m_id = s_next_id++;
    }
    
    int get_id() const {
        return m_id;
    }
}

class Enemy : Identifiable {
    Enemy() {
        assign_id();
    }
}

class Item : Identifiable {
    Item() {
        assign_id();
    }
}
```

## Namespaces

Namespaces help organize code and prevent naming conflicts:

```NVGT
namespace audio {
    void play_sound(string filename) {
        // Audio-specific implementation
    }
}

namespace visual {
    void play_sound(string filename) {
        // Different implementation for visual feedback
    }
}

void main() {
    audio::play_sound("explosion.ogg");
    visual::play_sound("flash.png");
}
```

## Type Aliases (typedef)

Create alternative names for types:

```NVGT
typedef int64 EntityID;
typedef double Distance;

void main() {
    EntityID player_id = 12345;
    Distance range = 42.5;
}
```

## Exception Handling

Handle runtime errors gracefully:

```NVGT
void main() {
    try {
        // Code that might throw an exception
        int result = risky_operation();
    } catch {
        // Handle the error
        alert("Error", "Something went wrong!");
    }
}

int risky_operation() {
    // Throw an exception
    throw("Invalid operation!");
    return 0;
}
```

## Preprocessor Directives

### #include

Include other script files:

```NVGT
#include "speech.nvgt"           // From NVGT's include folder
#include "my_utilities.nvgt"     // From your project folder
#include "../shared/common.nvgt" // Relative path
```

### #pragma Directives

Control compilation behavior:

```NVGT
// Include a plugin
#pragma plugin bass

// Embed an asset into the compiled executable
#pragma embed my_sounds.dat

// Include a document for distribution
#pragma document readme.txt

// Define the stub platform for compilation
#pragma stub windows

// Add additional assets
#pragma asset sounds/*
```

### Conditional Compilation

```NVGT
#define DEBUG

#if DEBUG
void log(string message) {
    // Only compiled in debug mode
    alert("Debug", message);
}
#endif

#ifndef RELEASE
// Code for non-release builds
#endif
```

## Shared Code

The `shared` keyword allows code to be shared across multiple script modules:

```NVGT
shared class SharedConfig {
    static int max_players = 4;
    static string game_name = "My Game";
}

shared interface Plugin {
    void initialize();
    void shutdown();
}
```

## Best Practices

### Variable Naming

* Use descriptive names: `player_health` not `ph`
* Use snake_case for variables and functions
* Use PascalCase for class names
* Use UPPER_CASE for constants

### Code Organization

* Keep functions short and focused
* Use classes to group related data and behavior
* Separate code into multiple files for large projects
* Comment complex logic

### Performance Tips

* Use `const` and references for large objects
* Prefer integers over floating-point when possible
* Use `reserve()` on arrays you know will grow
* Avoid string concatenation in tight loops

This reference covers the core features of AngelScript as used in NVGT. For information about NVGT-specific classes and functions like `sound`, `timer`, `pathfinder`, and more, see the API Reference section of this documentation.
