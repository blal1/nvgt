# APP_CALLBACK_MODE
Indicates whether the current script is executing in SDL callback mode (`true`) or in the traditional `main()` mode (`false`).

`const bool APP_CALLBACK_MODE;`

## Remarks:
In a script with a `main()` function, you write a loop and call `wait()` in it. In callback mode there is no such loop. Instead, NVGT calls a function named `app_iterate` over and over again, once per frame, until it asks to stop.

NVGT uses callback mode if a script defines `app_iterate()` and no `main()`. If a script defines both, `main()` is used unless the `--callbacks` command line option is given or `app.callback_mode` is set to true in the configuration. The `--legacy` option selects `main()`. This property lets code that is shared between scripts, such as an include, find out which mode is active.

### The functions
* `app_result app_iterate()` is required. It is called once per frame. Return APP_CONTINUE to keep going, APP_SUCCESS to exit, or APP_FAILURE to exit with an error. It can also return a bool, in which case true means continue and false means exit successfully.
* `app_result app_init()` is optional. It is called once at the beginning, and is the place to show your window and load sounds. If it returns anything but APP_CONTINUE, the program ends without calling `app_iterate`. It can also return a bool, or nothing.
* `app_result app_event(uint32 type)` is optional. It is called for each SDL event before the next frame, after NVGT has processed it, with the number that SDL gives to that type of event. It can also return nothing. You don't need it for normal input.
* `void app_quit(app_result result)` is optional. It is called once at the end, and is the place to save settings. The parameter can be left out.

### Things to know
* Input functions such as `key_pressed()` work as usual, and events are processed without calling `wait()`. If you do call it, do so at the end of `app_iterate`, after checking input. Input that arrives during the call is kept for the next frame.
* By default, `app_iterate` is called as often as possible, which uses a lot of processor time. Limit this with `sdl_set_hint("SDL_MAIN_CALLBACK_RATE", "200");`, where the second argument is the number of calls per second. Some platforms ignore this setting. On iOS, the default is at most 60 calls per second.
* If there is no `app_event` function, closing the window ends the program. If you define this function, it receives the event with the number 256 (SDL_EVENT_QUIT) instead, and must return APP_SUCCESS if the program should end.
* Variables that must be remembered between frames have to be global variables or properties of an object, because `app_iterate` returns after each frame.
* Coroutines created with `create_coroutine()` get a turn before each call to `app_iterate`, so there is no need to call `yield()` in these functions. The page of the app_result enumeration has the details.

## Example:
```NVGT
int position = 10;
app_result app_init() {
	if (@show_window("Callback example") == null) return APP_FAILURE;
	sdl_set_hint("SDL_MAIN_CALLBACK_RATE", "200"); // Call app_iterate about 200 times per second.
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Press the left and right arrows to move, or escape to exit.", true);
	return APP_CONTINUE;
}
app_result app_iterate() {
	if (key_pressed(KEY_ESCAPE)) return APP_SUCCESS;
	int old_position = position;
	if (key_repeating(KEY_LEFT)) position--;
	if (key_repeating(KEY_RIGHT)) position++;
	position = clamp(position, 0, 20);
	if (position != old_position) screen_reader_output(position + "", true);
	return APP_CONTINUE;
}
app_result app_event(uint32 type) {
	// 256 is SDL_EVENT_QUIT, sent when the user closes the window.
	return type == 256 ? APP_SUCCESS : APP_CONTINUE;
}
void app_quit(app_result result) {
	alert("Goodbye", result == APP_SUCCESS ? "Your last position was " + position + "." : "Something went wrong.");
}
```
