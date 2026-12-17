# Legacy Sound Pool (legacy_sound_pool.nvgt)

This include provides the original BGT-style sound pool implementation for NVGT's legacy sound system (prior to version 0.90.0).

**Important:** This is the legacy version of the sound pool. For new projects or projects using NVGT 0.90.0+, use the modern `sound_pool.nvgt` include instead, which is compatible with NVGT's current audio engine.

## Overview

The sound pool provides a convenient way to manage multiple sounds in a game environment with 1D, 2D, or 3D positioning. It handles:

- Automatic slot management and cleanup
- Listener-relative positioning and panning
- Out-of-earshot optimization (muting distant sounds)
- Support for looping and one-shot sounds
- Owner-based sound grouping
- Pack file support

## Legacy vs. Modern Sound Pool

| Feature | Legacy (`legacy_sound_pool.nvgt`) | Modern (`sound_pool.nvgt`) |
|---------|-----------------------------------|----------------------------|
| Audio Engine | Pre-0.90.0 engine | Miniaudio-based engine |
| Pack Interface | `pack@` | `pack_interface@` |
| Memory Streaming | `push_memory()` supported | Currently disabled |
| Effects | `set_fx()` string API | Planned for future |
| Spatialization | Manual via `set_position()` | Native engine spatialization |

## Classes

### sound_pool_item

Internal class holding data for a single sound slot. Do not instantiate directly.

### sound_pool

The main sound pool class for managing multiple positioned sounds.

## Basic Usage

```nvgt
#include "legacy_sound_pool.nvgt"

sound_pool pool;

void main() {
    show_window("Sound Pool Demo");
    
    float player_x = 50, player_y = 50;
    float rotation = 0;
    
    // Play a looping ambient sound at position (10, 10)
    int ambient = pool.play_2d("ambient.wav", player_x, player_y, 10, 10, true);
    
    // Play a one-shot sound effect
    pool.play_2d("footstep.wav", player_x, player_y, player_x + 5, player_y, false);
    
    // Main loop
    while (!key_pressed(KEY_ESCAPE)) {
        wait(5);
        
        // Update player position
        if (key_down(KEY_UP)) player_y += 0.5;
        if (key_down(KEY_DOWN)) player_y -= 0.5;
        if (key_down(KEY_LEFT)) player_x -= 0.5;
        if (key_down(KEY_RIGHT)) player_x += 0.5;
        
        // Update the pool's listener position
        pool.update_listener_2d(player_x, player_y, rotation);
    }
    
    pool.destroy_all();
}
```

## Key Methods

### Playing Sounds

| Method | Description |
|--------|-------------|
| `play_stationary()` | Play a non-positioned sound |
| `play_1d()` | Play with left/right positioning only |
| `play_2d()` | Play with X/Y positioning |
| `play_3d()` | Play with full 3D positioning |
| `play_extended()` | Full control over all parameters |

### Managing Sounds

| Method | Description |
|--------|-------------|
| `pause_sound(slot)` | Pause a specific sound |
| `resume_sound(slot)` | Resume a paused sound |
| `destroy_sound(slot)` | Stop and remove a sound |
| `pause_all()` | Pause all sounds |
| `resume_all()` | Resume all sounds |
| `destroy_all()` | Stop and remove all sounds |

### Updating Positions

| Method | Description |
|--------|-------------|
| `update_listener_1d()` | Update listener X position |
| `update_listener_2d()` | Update listener X/Y and rotation |
| `update_listener_3d()` | Update listener X/Y/Z and rotation |
| `update_sound_1d/2d/3d()` | Update a sound's position |

### Querying

| Method | Description |
|--------|-------------|
| `sound_is_active(slot)` | Check if a slot contains an active sound |
| `sound_is_playing(slot)` | Check if a sound is currently playing |
| `get_sound_by_owner()` | Find a sound by its owner string |

## Properties

| Property | Type | Description |
|----------|------|-------------|
| `max_distance` | int | Maximum audible distance (0 = unlimited) |
| `pan_step` | float | Panning sensitivity |
| `volume_step` | float | Volume falloff rate |
| `behind_pitch_decrease` | float | Pitch reduction for sounds behind listener |
| `hrtf` | bool | Enable HRTF processing |
| `y_is_elevation` | bool | Treat Y as vertical axis |

## Original Credits

The sound pool was originally part of BGT (Blastbay Game Toolkit), Copyright (C) 2010-2014 Blastbay Studios, released under a zlib-like license.
