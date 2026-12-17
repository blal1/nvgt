# Pathfinder Tutorial

Pathfinding is a fundamental technique in game development that allows characters, enemies, and other entities to navigate around obstacles intelligently. This tutorial teaches you how to use NVGT's `pathfinder` class to implement smart navigation in your games.

## Introduction

Imagine a maze with walls, doors, and hazards. When an enemy needs to chase the player, it cannot simply move in a straight line—it must find a path that avoids obstacles. This is where pathfinding comes in. The pathfinder analyzes your game world and calculates the best route from one point to another.

NVGT's pathfinder uses the A* (A-star) algorithm, one of the most efficient and widely-used pathfinding algorithms. It finds optimal or near-optimal paths while minimizing computational overhead.

## Understanding Coordinates

Before diving into pathfinding, it is important to understand how coordinates work. NVGT's pathfinder supports full 3D coordinates (x, y, z), making it suitable for:

* **2D grid games**: Side-scrollers, top-down maps (use x and y, set z to 0)
* **3D environments**: Multi-floor buildings, flying games (use all three axes)

The pathfinder works with integer coordinates, treating your game world as a grid of discrete cells.

## Creating a Pathfinder

Create a pathfinder object to begin:

```NVGT
pathfinder pf;
```

You can optionally specify cache size and whether to enable path caching:

```NVGT
// Cache size of 2048 nodes, caching enabled
pathfinder pf(2048, true);

// Larger cache for complex maps
pathfinder big_pf(16384, true);

// Disable caching (required for certain callback types)
pathfinder uncached_pf(1024, false);
```

## The Callback Function

The pathfinder does not know anything about your game world—you must tell it which cells are passable and which are blocked. This is done through a callback function that the pathfinder calls repeatedly while searching for a path.

### Basic Callback

The simplest callback takes the coordinates of a cell being evaluated and returns a difficulty value from 0 to 10:

* **0**: Cell is completely clear, no cost to traverse
* **1-9**: Cell has some traversal cost (higher = more difficult)
* **10**: Cell is impassable (wall, void, etc.)

```NVGT
int my_callback(int x, int y, int z, any@ callback_data = null) {
    // Check if this cell is a wall
    if (is_wall(x, y, z)) return 10;  // Impassable
    
    // Check if this cell is water (harder to traverse)
    if (is_water(x, y, z)) return 3;  // Moderate difficulty
    
    // Otherwise, cell is clear
    return 0;
}
```

Register your callback with the pathfinder:

```NVGT
pf.set_callback_function(my_callback);
```

### Understanding Callback Returns

The return value affects path selection:

| Value | Meaning | Example |
|-------|---------|---------|
| 0 | Free passage | Open floor, grass |
| 1-2 | Slight difficulty | Rough terrain, shallow puddles |
| 3-5 | Moderate difficulty | Deep water, mud, tall grass |
| 6-9 | High difficulty | Fire, acid (dangerous but passable) |
| 10 | Impassable | Walls, solid obstacles |

The pathfinder prefers paths with lower total cost. A straight path through difficulty-5 terrain might be avoided in favor of a longer path through clear terrain.

## Finding a Path

Once you have set up your callback, finding a path is straightforward:

```NVGT
vector[]@ path = pf.find(start_x, start_y, start_z, end_x, end_y, end_z);
```

The function returns an array of `vector` objects representing each step of the path. If no path exists, the array is empty.

```NVGT
void main() {
    pathfinder pf;
    pf.set_callback_function(my_callback);
    
    // Find path from (0,0,0) to (10,10,0)
    vector[]@ path = pf.find(0, 0, 0, 10, 10, 0);
    
    if (path.length() == 0) {
        alert("Navigation", "No path found!");
        return;
    }
    
    alert("Navigation", "Path found with " + path.length() + " steps!");
    
    // The path contains each position to visit
    for (uint i = 0; i < path.length(); i++) {
        // path[i].x, path[i].y, path[i].z are the coordinates
    }
}
```

**Note**: The returned path does not include the starting position—it begins with the first step toward the destination.

## Complete Example: Simple Maze

Here is a complete example demonstrating a simple maze with walls:

```NVGT
// Define our maze as a 2D array
// 0 = floor, 1 = wall
int[][] maze;
const int MAZE_WIDTH = 20;
const int MAZE_HEIGHT = 15;

void setup_maze() {
    maze.resize(MAZE_WIDTH);
    for (int x = 0; x < MAZE_WIDTH; x++) {
        maze[x].resize(MAZE_HEIGHT);
        for (int y = 0; y < MAZE_HEIGHT; y++) {
            maze[x][y] = 0;  // Default to floor
        }
    }
    
    // Add some walls
    for (int x = 5; x < 15; x++) {
        maze[x][5] = 1;   // Horizontal wall
        maze[x][10] = 1;  // Another horizontal wall
    }
    
    // Create openings
    maze[7][5] = 0;   // Door in first wall
    maze[12][10] = 0; // Door in second wall
}

// Pathfinder callback
int maze_callback(int x, int y, int z, any@ callback_data = null) {
    // Out of bounds = impassable
    if (x < 0 or x >= MAZE_WIDTH or y < 0 or y >= MAZE_HEIGHT) {
        return 10;
    }
    
    // Check the maze array
    if (maze[x][y] == 1) {
        return 10;  // Wall
    }
    
    return 0;  // Clear
}

void main() {
    setup_maze();
    
    pathfinder pf;
    pf.set_callback_function(maze_callback);
    
    // Find path from corner to corner
    vector[]@ path = pf.find(0, 0, 0, 19, 14, 0);
    
    if (path.length() == 0) {
        alert("Maze", "No path through the maze!");
        return;
    }
    
    // Build a string showing the path
    string result = "Path found!\n\nSteps:\n";
    for (uint i = 0; i < path.length(); i++) {
        result += "Step " + (i + 1) + ": (" + int(path[i].x) + ", " + int(path[i].y) + ")\n";
    }
    
    alert("Maze Solver", result);
}
```

## Diagonal Movement

By default, the pathfinder only allows movement in the four cardinal directions (north, south, east, west). To enable diagonal movement:

```NVGT
pf.allow_diagonals = true;
```

With diagonals enabled, entities can move in eight directions, often resulting in shorter, more natural paths.

```NVGT
pathfinder pf;
pf.allow_diagonals = true;
pf.set_callback_function(my_callback);

// Now paths can include diagonal moves
vector[]@ path = pf.find(0, 0, 0, 10, 10, 0);
```

**Note**: When diagonals are enabled, the pathfinder uses proper diagonal costs (approximately 1.414 times the orthogonal cost) for accurate distance calculations.

## 3D Pathfinding

NVGT's pathfinder fully supports three-dimensional navigation:

```NVGT
// Define a 3D world
bool[][][] world;  // true = blocked, false = clear

int world_callback(int x, int y, int z, any@ callback_data = null) {
    if (x < 0 or x >= 50 or y < 0 or y >= 50 or z < 0 or z >= 10) {
        return 10;  // Out of bounds
    }
    
    return world[x][y][z] ? 10 : 0;
}

void main() {
    // Initialize world...
    
    pathfinder pf;
    pf.allow_diagonals = true;
    pf.set_callback_function(world_callback);
    
    // Find path across floors
    vector[]@ path = pf.find(5, 5, 0, 45, 45, 5);
}
```

The pathfinder considers all 18 possible movement directions in 3D (6 orthogonal + 12 diagonal combinations).

## Advanced Callback with Parent State

For more sophisticated pathfinding, you can use a callback that also receives the parent cell coordinates—the cell the pathfinder is coming from:

```NVGT
int advanced_callback(int x, int y, int z, int parent_x, int parent_y, int parent_z, any@ callback_data = null) {
    // One-way door: easy to pass east-to-west, impossible west-to-east
    if (x == 10 and y == 5) {
        if (parent_x < x) {
            return 10;  // Coming from west, blocked
        }
        return 0;  // Coming from east, allowed
    }
    
    return is_blocked(x, y, z) ? 10 : 0;
}
```

**Important**: This advanced callback type is incompatible with path caching. Create the pathfinder with caching disabled:

```NVGT
pathfinder pf(1024, false);  // Caching disabled
pf.set_callback_function(advanced_callback);
```

## Passing Data to the Callback

You can pass custom data to your callback function using the `any` type:

```NVGT
class PathContext {
    bool can_fly;
    bool can_swim;
    int team_id;
}

int context_callback(int x, int y, int z, any@ callback_data = null) {
    PathContext@ ctx;
    if (callback_data !is null) {
        callback_data.retrieve(@ctx);
    }
    
    if (is_water(x, y, z)) {
        if (ctx !is null and ctx.can_swim) {
            return 2;  // Swimmer can pass with some cost
        }
        return 10;  // Non-swimmer cannot pass
    }
    
    if (is_air(x, y, z)) {
        if (ctx !is null and ctx.can_fly) {
            return 0;  // Flyer passes freely
        }
        return 10;  // Non-flyer cannot pass
    }
    
    return 0;
}

void main() {
    pathfinder pf;
    pf.set_callback_function(context_callback);
    
    // Create context for a flying unit
    PathContext flying_unit;
    flying_unit.can_fly = true;
    flying_unit.can_swim = false;
    
    any context;
    context.store(@flying_unit);
    
    // Pass context to find()
    vector[]@ path = pf.find(0, 0, 0, 20, 20, 5, context);
}
```

## Desperation Factor

The desperation factor allows entities to take paths they would normally avoid when no better option exists. It ranges from 0 (normal) to 10 (maximum desperation).

```NVGT
int hazard_callback(int x, int y, int z, any@ callback_data = null) {
    if (is_fire(x, y, z)) return 8;  // Very dangerous
    if (is_wall(x, y, z)) return 10; // Impassable
    return 0;
}

void main() {
    pathfinder pf;
    pf.set_callback_function(hazard_callback);
    
    // Normal pathfinding avoids fire
    pf.desperation_factor = 0;
    vector[]@ safe_path = pf.find(0, 0, 0, 20, 20, 0);
    
    // Desperate pathfinding may go through fire
    pf.desperation_factor = 5;
    vector[]@ desperate_path = pf.find(0, 0, 0, 20, 20, 0);
}
```

The desperation factor is subtracted from difficulty values (but cannot reduce them below 0 or make 10 passable). This is useful for:

* Enemies becoming more aggressive as the player nears victory
* Characters taking risks when health is critical
* Creating difficulty-based AI behavior

## Search Range Limiting

For large worlds or performance-critical situations, limit how far the pathfinder searches:

```NVGT
pf.search_range = 50;  // Only search within 50 cells of start
```

If the destination is farther than the search range, an empty path is returned. Set to 0 for unlimited range (default).

## Resetting and Caching

The pathfinder caches terrain difficulty data to improve performance on repeated searches. Use `reset()` to clear this cache:

```NVGT
pf.reset();  // Clear all cached data
```

Enable automatic reset before each search if your terrain changes frequently:

```NVGT
pf.automatic_reset = true;
```

## Path Cost

After finding a path, you can check the total traversal cost:

```NVGT
vector[]@ path = pf.find(0, 0, 0, 20, 20, 0);
if (path.length() > 0) {
    float cost = pf.total_cost;
    // Cost represents the sum of all terrain difficulties plus distance
}
```

## Canceling a Search

For very long paths in complex terrain, you might want to cancel an ongoing search:

```NVGT
pf.cancel();
```

This is typically used in multi-threaded scenarios or when implementing search timeouts.

## Practical Example: Enemy Chase AI

Here is a practical example of an enemy that chases the player around obstacles:

```NVGT
#include "speech.nvgt"

// Simple game world
const int WORLD_SIZE = 30;
int[][] world;  // 0 = floor, 1 = wall

int player_x = 2, player_y = 2;
int enemy_x = 25, enemy_y = 25;
pathfinder@ enemy_pathfinder;
vector[]@ current_path;
uint path_index = 0;
timer move_timer;

int terrain_callback(int x, int y, int z, any@ callback_data = null) {
    if (x < 0 or x >= WORLD_SIZE or y < 0 or y >= WORLD_SIZE) {
        return 10;
    }
    return world[x][y] == 1 ? 10 : 0;
}

void setup_world() {
    world.resize(WORLD_SIZE);
    for (int x = 0; x < WORLD_SIZE; x++) {
        world[x].resize(WORLD_SIZE);
    }
    
    // Create some walls
    for (int i = 5; i < 25; i++) {
        world[10][i] = 1;  // Vertical wall with gap
        world[20][i] = 1;
    }
    world[10][15] = 0;  // Gap in first wall
    world[20][10] = 0;  // Gap in second wall
}

void update_enemy_path() {
    @current_path = enemy_pathfinder.find(enemy_x, enemy_y, 0, player_x, player_y, 0);
    path_index = 0;
}

void move_enemy() {
    if (current_path is null or path_index >= current_path.length()) {
        return;
    }
    
    // Move to next position in path
    enemy_x = int(current_path[path_index].x);
    enemy_y = int(current_path[path_index].y);
    path_index++;
    
    // Check if caught player
    if (enemy_x == player_x and enemy_y == player_y) {
        speak("The enemy caught you!");
    }
}

void main() {
    show_window("Chase Game");
    setup_world();
    
    @enemy_pathfinder = pathfinder();
    enemy_pathfinder.allow_diagonals = true;
    enemy_pathfinder.set_callback_function(terrain_callback);
    
    speak("Use arrow keys to move. Escape to quit.");
    update_enemy_path();
    
    while (true) {
        wait(5);
        
        if (key_pressed(KEY_ESCAPE)) break;
        
        // Player movement
        int new_x = player_x, new_y = player_y;
        if (key_pressed(KEY_LEFT)) new_x--;
        if (key_pressed(KEY_RIGHT)) new_x++;
        if (key_pressed(KEY_UP)) new_y++;
        if (key_pressed(KEY_DOWN)) new_y--;
        
        // Check bounds and walls
        if (new_x >= 0 and new_x < WORLD_SIZE and new_y >= 0 and new_y < WORLD_SIZE) {
            if (world[new_x][new_y] == 0) {
                player_x = new_x;
                player_y = new_y;
                update_enemy_path();  // Recalculate when player moves
            }
        }
        
        // Move enemy every 500ms
        if (move_timer.elapsed >= 500) {
            move_timer.restart();
            move_enemy();
        }
    }
}
```

## Performance Tips

1. **Use appropriate cache sizes**: Larger caches improve performance for complex terrain but use more memory
2. **Enable caching**: Unless using parent-aware callbacks, keep caching enabled
3. **Limit search range**: For large worlds, limit search range to what is reasonable
4. **Batch path requests**: Avoid calling `find()` every frame; recalculate only when needed
5. **Consider desperation**: High desperation can find paths faster when terrain is complex

## Legacy BGT Compatibility

NVGT also supports a 2D-only callback format for compatibility with BGT:

```NVGT
int bgt_style_callback(int x, int y, int parent_x, int parent_y, string user_data) {
    // 2D only, string-based user data
    return is_blocked(x, y) ? 10 : 0;
}

pathfinder pf(1024, false);  // Must disable caching
pf.set_callback_function(bgt_style_callback);

// Legacy 2D find function
vector[]@ path = pf.find(start_x, start_y, end_x, end_y, "user data string");
```

This format is provided for porting BGT games; new projects should use the modern 3D-aware callbacks.

## Summary

The pathfinder is a powerful tool for creating intelligent navigation in your games. Key points to remember:

* Create a callback function that describes your terrain
* Return 0-9 for traversable terrain (higher = more difficult)
* Return 10 for impassable obstacles
* Enable diagonal movement for more natural paths
* Use the desperation factor for context-sensitive pathfinding
* Reset the cache when terrain changes
* Consider search range limits for large worlds

With these techniques, your game entities can navigate complex environments intelligently, creating more immersive and challenging gameplay experiences.
