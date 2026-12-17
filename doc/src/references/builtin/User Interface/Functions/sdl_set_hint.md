# sdl_set_hint
Set an SDL hint to control low-level behavior.

`bool sdl_set_hint(const string&in hint, const string&in value, int priority = SDL_HINT_NORMAL);`

## Arguments:
* const string&in hint: the name of the hint.
* const string&in value: the value to set.
* int priority: the priority level (from the sdl_hint_priority enum).

## Returns:
bool: true if the hint was set, false if it wasn't (usually because a higher priority setting exists).

## Remarks:
SDL hints control various low-level behaviors. Some hints must be set before creating a window or renderer to take effect. See SDL documentation for available hints and their possible values.

## Example:
```NVGT
void main() {
	// Request a specific renderer
	sdl_set_hint("SDL_RENDER_DRIVER", "opengl");
	show_window("Test", 640, 480);
}
```
