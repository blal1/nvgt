# sdl_hint_priority
The priority level when setting SDL hints.

* SDL_HINT_DEFAULT: default priority; can be overridden by environment variables.
* SDL_HINT_NORMAL: normal priority; overrides defaults but can be overridden by other calls.
* SDL_HINT_OVERRIDE: highest priority; cannot be overridden by subsequent calls.

## Remarks:
Use these values with `sdl_set_hint()` to control how hints are applied. Higher priority settings are not replaced by lower priority ones.
