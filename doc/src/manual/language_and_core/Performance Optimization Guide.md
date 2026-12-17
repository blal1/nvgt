# Performance Optimization Guide

A well-performing game provides a smooth, responsive experience for players. This guide covers techniques for identifying and resolving performance issues in NVGT games, from profiling your code to optimizing audio, memory, and processing.

## Understanding Performance

Performance issues typically fall into several categories:

* **CPU bottlenecks**: Too much computation per frame
* **Memory pressure**: Excessive allocations causing garbage collection pauses
* **I/O delays**: Slow disk or network operations blocking gameplay
* **Audio stuttering**: Too many sounds or inefficient loading

Before optimizing, it is essential to identify where the actual problems lie. Premature optimization often wastes development time on code that is not causing issues.

## Profiling Your Code

NVGT includes a built-in profiler that measures how much time is spent in each function. This is the most important tool for identifying performance bottlenecks.

### Basic Profiling

```NVGT
void main() {
    start_profiling();
    
    // Run your game or the code you want to profile
    game_loop();
    
    stop_profiling();
    
    // Get the profiling report
    string report = generate_profile();
    
    // Display or save the report
    file f;
    f.open("profile_report.txt", "w");
    f.write(report);
    f.close();
    
    alert("Profiling Complete", "Report saved to profile_report.txt");
}
```

### Understanding Profile Output

The profiler generates a report listing functions sorted by time consumed:

```
total functions called: 42
total execution time: 5000ms

void game_loop(): 4500ms (90.000%)
void update_enemies(): 2100ms (42.000%)
void check_collisions(): 1500ms (30.000%)
void render_audio(): 800ms (16.000%)
void main(): 500ms (10.000%)
```

This report tells you:
* `update_enemies()` takes 42% of your game's time
* `check_collisions()` takes 30%
* These two functions are prime candidates for optimization

### Profiling Specific Sections

You can reset the profiler to measure specific sections:

```NVGT
void measure_level_generation() {
    reset_profiler();
    start_profiling();
    
    generate_level();
    
    stop_profiling();
    string report = generate_profile();
    // Analyze report...
}
```

### Manual Timing

For quick measurements without full profiling, use the `timer` class:

```NVGT
void measure_operation() {
    timer t;
    
    expensive_operation();
    
    int elapsed = t.elapsed;
    alert("Timing", "Operation took " + elapsed + "ms");
}
```

For high-precision timing, use `microticks()`:

```NVGT
void precise_measurement() {
    uint64 start = microticks();
    
    fast_operation();
    
    uint64 end = microticks();
    uint64 microseconds = end - start;
    
    // Convert to milliseconds
    double ms = microseconds / 1000.0;
}
```

## The Main Loop

The game loop is the heart of performance. A well-structured loop ensures consistent frame timing.

### Basic Loop Structure

```NVGT
void main() {
    show_window("My Game");
    
    while (game_running) {
        wait(5);  // Essential: yields CPU time
        
        process_input();
        update_game();
        update_audio();
    }
}
```

### The Importance of wait()

The `wait()` function is crucial for performance:

```NVGT
// BAD: 100% CPU usage, system instability
while (true) {
    // No wait!
}

// GOOD: Reasonable CPU usage
while (true) {
    wait(5);  // 5ms pause between iterations
    // Game logic...
}
```

`wait()` does more than pause execution:
* Yields CPU time to other processes
* Processes window events
* Triggers incremental garbage collection
* Prevents system instability

**Rule**: Always include `wait()` in any loop that runs for an extended period.

### Frame-Rate Independent Updates

For consistent gameplay across different machines, use delta time:

```NVGT
timer frame_timer;
float delta_time;

void main() {
    show_window("My Game");
    
    while (game_running) {
        // Calculate time since last frame
        delta_time = frame_timer.elapsed / 1000.0;  // Convert to seconds
        frame_timer.restart();
        
        wait(5);
        
        update_game(delta_time);
    }
}

void update_game(float dt) {
    // Movement is consistent regardless of frame rate
    player_x += velocity_x * dt;
    player_y += velocity_y * dt;
}
```

## Memory Management

NVGT uses garbage collection to automatically free unused memory. Understanding how it works helps you write efficient code.

### Garbage Collection Modes

NVGT offers three garbage collection modes:

```NVGT
// Mode 1: Manual only
set_garbage_collect_mode(1);
// You must call garbage_collect() explicitly

// Mode 2: Incremental (default)
set_garbage_collect_mode(2);
// Small amounts collected during wait()

// Mode 3: Threaded
set_garbage_collect_mode(3);
// Collection runs in a background thread
```

### Explicit Garbage Collection

Call `garbage_collect()` during natural pauses in gameplay:

```NVGT
void on_level_complete() {
    // Good time for cleanup - player expects a brief pause
    unload_level_resources();
    garbage_collect();
    load_next_level();
}

void on_game_over() {
    // Another good opportunity
    garbage_collect();
    show_game_over_screen();
}
```

### Avoiding Memory Pressure

Reduce garbage collection overhead by minimizing allocations in hot paths:

```NVGT
// BAD: Creates new string every frame
void update_bad() {
    string status = "Health: " + health;  // New string allocation
    string position = "Position: " + x + ", " + y;  // Another allocation
}

// BETTER: Reuse objects where possible
string status_buffer;
void update_better() {
    // Only update when values change
    if (health_changed) {
        status_buffer = "Health: " + health;
        health_changed = false;
    }
}
```

### Array Optimization

Pre-allocate array capacity when you know the approximate size:

```NVGT
// BAD: Many small allocations as array grows
int[] data;
for (int i = 0; i < 10000; i++) {
    data.insert_last(i);  // May reallocate multiple times
}

// GOOD: Single allocation
int[] data;
data.reserve(10000);  // Pre-allocate space
for (int i = 0; i < 10000; i++) {
    data.insert_last(i);  // No reallocation needed
}
```

This technique dramatically improves performance for large arrays:

```NVGT
void demonstrate_reserve() {
    timer t;
    
    // Without reserve
    int[] list1;
    t.restart();
    for (int i = 0; i < 100000; i++) {
        list1.insert_last(i);
    }
    int without_reserve = t.elapsed;
    
    // With reserve
    int[] list2;
    list2.reserve(100000);
    t.restart();
    for (int i = 0; i < 100000; i++) {
        list2.insert_last(i);
    }
    int with_reserve = t.elapsed;
    
    // with_reserve is typically 100x+ faster
}
```

## Sound Optimization

Audio is often the largest performance factor in audio games. Optimize carefully.

### Sound Preloading

Loading sounds from disk is slow. Preload frequently-used sounds at startup:

```NVGT
class preload_cache {
    sound@[] sounds;
    string[] filenames;
    
    void add(string filename) {
        sound s;
        if (s.load(filename)) {
            sounds.insert_last(s);
            filenames.insert_last(filename);
        }
    }
    
    void clear() {
        sounds.resize(0);
        filenames.resize(0);
        garbage_collect();
    }
}

preload_cache cache;

void preload_level_sounds() {
    cache.add("footstep.ogg");
    cache.add("jump.ogg");
    cache.add("enemy_hit.ogg");
    cache.add("pickup.ogg");
    // These sounds are now in memory and load instantly
}
```

When NVGT loads a sound that is already in memory, it clones the data instead of reading from disk. This makes subsequent loads nearly instant.

### Sound Pooling

Reuse sound objects instead of creating new ones:

```NVGT
class sound_pool_simple {
    sound@[] pool;
    uint pool_index = 0;
    const uint POOL_SIZE = 32;
    
    sound_pool_simple() {
        pool.resize(POOL_SIZE);
        for (uint i = 0; i < POOL_SIZE; i++) {
            @pool[i] = sound();
        }
    }
    
    sound@ get() {
        sound@ s = pool[pool_index];
        pool_index = (pool_index + 1) % POOL_SIZE;
        s.stop();
        return s;
    }
    
    void play(string filename, float volume = 0, float pan = 0) {
        sound@ s = get();
        s.load(filename);
        s.volume = volume;
        s.pan = pan;
        s.play();
    }
}
```

For more advanced spatial audio, use the `sound_pool.nvgt` include.

### Avoid Excessive Streams

Streaming sounds (for music, ambience) is memory-efficient but CPU-intensive:

```NVGT
// Use load() for short sounds (effects)
sound sfx;
sfx.load("explosion.ogg");

// Use load() for most sounds - NVGT automatically optimizes
// streaming is handled internally based on file size
sound music;
music.load("background_music.ogg");
music.play_looped();
```

Modern NVGT automatically handles the streaming/loading decision based on file characteristics. Trust the defaults unless profiling shows issues.

### Limit Simultaneous Sounds

Too many sounds playing at once causes stuttering:

```NVGT
const int MAX_SOUNDS = 32;
int active_sound_count = 0;

bool can_play_sound() {
    return active_sound_count < MAX_SOUNDS;
}

void play_sound_limited(sound@ s) {
    if (!can_play_sound()) return;
    
    s.play();
    active_sound_count++;
    // Decrement when sound finishes (using callbacks or polling)
}
```

## String Optimization

String operations are slower than numeric operations. Optimize string handling in performance-critical code.

### Avoid String Comparisons in Hot Paths

```NVGT
// SLOW: String comparison
void update_slow() {
    if (enemy_type == "robot") {
        // Handle robot...
    } else if (enemy_type == "alien") {
        // Handle alien...
    }
}

// FAST: Integer comparison
enum EnemyType {
    ROBOT,
    ALIEN,
    ZOMBIE
}

void update_fast() {
    switch (enemy_type) {
        case ROBOT:
            // Handle robot...
            break;
        case ALIEN:
            // Handle alien...
            break;
    }
}
```

### Cache String Results

```NVGT
// SLOW: Rebuilds string every call
string get_status_slow() {
    return "Player: " + name + " HP: " + health + "/" + max_health;
}

// FAST: Cache and update only when needed
string cached_status;
bool status_dirty = true;

string get_status_fast() {
    if (status_dirty) {
        cached_status = "Player: " + name + " HP: " + health + "/" + max_health;
        status_dirty = false;
    }
    return cached_status;
}

void set_health(int new_health) {
    health = new_health;
    status_dirty = true;  // Mark for update
}
```

## Algorithm Optimization

Choose efficient algorithms for common operations.

### Spatial Partitioning

For collision detection with many objects, use spatial partitioning:

```NVGT
class spatial_grid {
    dictionary cells;
    int cell_size;
    
    spatial_grid(int size = 100) {
        cell_size = size;
    }
    
    string get_cell_key(int x, int y) {
        int cx = x / cell_size;
        int cy = y / cell_size;
        return cx + "," + cy;
    }
    
    void add_entity(entity@ e) {
        string key = get_cell_key(int(e.x), int(e.y));
        entity@[]@ cell;
        
        if (!cells.exists(key)) {
            entity@[] new_cell;
            cells.set(key, new_cell);
        }
        
        cells.get(key, @cell);
        cell.insert_last(e);
    }
    
    entity@[]@ get_nearby(int x, int y) {
        // Only check entities in same and adjacent cells
        // Much faster than checking all entities
        string key = get_cell_key(x, y);
        entity@[]@ result;
        cells.get(key, @result);
        return result;
    }
}
```

### Early Exit Patterns

Exit loops and functions as soon as possible:

```NVGT
// SLOW: Always checks everything
bool find_target_slow(entity@[]@ entities, int target_id) {
    entity@ result = null;
    for (uint i = 0; i < entities.length(); i++) {
        if (entities[i].id == target_id) {
            @result = entities[i];
        }
    }
    return result !is null;
}

// FAST: Returns immediately when found
bool find_target_fast(entity@[]@ entities, int target_id) {
    for (uint i = 0; i < entities.length(); i++) {
        if (entities[i].id == target_id) {
            return true;  // Found it, stop looking
        }
    }
    return false;
}
```

### Avoid Redundant Work

Cache expensive calculations:

```NVGT
// SLOW: Calculates distance every access
float get_distance_slow() {
    return sqrt(dx * dx + dy * dy + dz * dz);
}

// FAST: Calculate once, cache result
float cached_distance;
bool distance_valid = false;

float get_distance_fast() {
    if (!distance_valid) {
        cached_distance = sqrt(dx * dx + dy * dy + dz * dz);
        distance_valid = true;
    }
    return cached_distance;
}

void on_position_changed() {
    distance_valid = false;  // Invalidate cache
}
```

## I/O Optimization

Disk and network operations can cause noticeable pauses.

### Batch File Operations

```NVGT
// SLOW: Many small writes
void save_slow(int[] data) {
    file f;
    f.open("data.bin", "wb");
    for (uint i = 0; i < data.length(); i++) {
        f.write("" + data[i] + "\n");  // Individual write per item
    }
    f.close();
}

// FAST: Single write
void save_fast(int[] data) {
    string buffer = "";
    for (uint i = 0; i < data.length(); i++) {
        buffer += "" + data[i] + "\n";
    }
    
    file f;
    f.open("data.bin", "wb");
    f.write(buffer);  // One write operation
    f.close();
}
```

### Asynchronous Operations

For large files, consider loading in chunks to avoid freezing:

```NVGT
class async_loader {
    string[] files_to_load;
    uint current_index = 0;
    int files_per_frame = 2;
    
    bool is_loading() {
        return current_index < files_to_load.length();
    }
    
    void update() {
        if (!is_loading()) return;
        
        for (int i = 0; i < files_per_frame and is_loading(); i++) {
            load_file(files_to_load[current_index]);
            current_index++;
        }
    }
    
    float get_progress() {
        if (files_to_load.length() == 0) return 1.0;
        return float(current_index) / files_to_load.length();
    }
}
```

## Common Pitfalls

### Pitfall 1: Tight Loops Without wait()

```NVGT
// DANGEROUS: Freezes the system
while (!condition) {
    check_something();
}

// SAFE: Includes wait
while (!condition) {
    wait(5);
    check_something();
}
```

### Pitfall 2: Creating Objects in Loops

```NVGT
// SLOW: Creates new sound every iteration
void play_footsteps_slow() {
    while (walking) {
        sound s;  // New object each time!
        s.load("footstep.ogg");
        s.play();
        wait(300);
    }
}

// FAST: Reuse sound object
void play_footsteps_fast() {
    sound s;
    s.load("footstep.ogg");
    
    while (walking) {
        s.stop();
        s.play();
        wait(300);
    }
}
```

### Pitfall 3: Unnecessary Work Every Frame

```NVGT
// SLOW: Sorts every frame
void update_slow() {
    enemies.sort_by_distance();  // Even if nothing moved!
    // Process enemies...
}

// FAST: Sort only when needed
bool enemies_moved = false;

void update_fast() {
    if (enemies_moved) {
        enemies.sort_by_distance();
        enemies_moved = false;
    }
    // Process enemies...
}
```

## Performance Checklist

Use this checklist when optimizing:

1. **Profile first**: Use `start_profiling()` to find actual bottlenecks
2. **Check wait() calls**: Ensure all long-running loops have `wait(5)`
3. **Preload sounds**: Load frequently-used sounds at startup
4. **Reserve array capacity**: Use `reserve()` for arrays that will grow
5. **Avoid string comparisons**: Use enums or integers for type checking
6. **Cache expensive results**: Store and reuse calculated values
7. **Batch I/O operations**: Combine multiple small operations
8. **Call garbage_collect()**: Clean up at natural pause points
9. **Limit simultaneous sounds**: Cap the number of playing sounds
10. **Use spatial partitioning**: For collision detection with many objects

## Summary

Performance optimization is an iterative process:

1. **Measure**: Use the profiler to identify bottlenecks
2. **Analyze**: Understand why the code is slow
3. **Optimize**: Apply targeted improvements
4. **Verify**: Re-profile to confirm improvements

Focus your efforts on code that the profiler identifies as problematic. Well-optimized games provide smooth, responsive experiences that keep players engaged.

Remember: readable, maintainable code is usually more important than micro-optimizations. Only optimize when profiling shows a real problem.
