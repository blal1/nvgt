# sdl_get_hint
Get the current value of an SDL hint.

`string sdl_get_hint(const string&in hint);`

## Arguments:
* const string&in hint: the name of the hint.

## Returns:
string: the current value of the hint, or an empty string if not set.

## Remarks:
SDL hints control various low-level behaviors. The hint names are strings like "SDL_RENDER_DRIVER" or "SDL_HINT_RENDER_SCALE_QUALITY". See SDL documentation for available hints.
