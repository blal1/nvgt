# sdl_get_hint
Get the current value of an SDL hint.

`string sdl_get_hint(const string&in hint);`

## Arguments:
* const string&in hint: the name of the hint.

## Returns:
string: the current value of the hint, or an empty string if it isn't set.

## Remarks:
SDL is the library NVGT uses for windows and input, and hints are its settings for various low-level behaviors. Their names are strings like "SDL_RENDER_DRIVER" or "SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS". Note that the SDL documentation lists constants that begin with SDL_HINT_. The name you need is the string that the constant stands for, which is also given there. An empty result can also mean that the hint doesn't exist.

## Example:
```NVGT
void main() {
	string driver = sdl_get_hint("SDL_RENDER_DRIVER");
	alert("Renderer", driver.empty() ? "SDL chooses the renderer by itself." : "The preferred renderer is " + driver + ".");
}
```
