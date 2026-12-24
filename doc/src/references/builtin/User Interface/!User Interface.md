# user interface
This section contains everything that involves directly interacting with the user, be that by showing a window, checking the state of a key, or placing data onto the user's clipboard. It covers input such as from the keyboard, the mouse, gamepads and touch screens, and also generic output such as an alert box.

## The window and the main loop
Nearly every game has a window and a loop that repeats many times per second until the player exits. Even a game without any graphics needs the window, because the operating system only sends keyboard, mouse and touch input to the window that has the focus.

This is the usual structure of a game:

```NVGT
void main() {
	show_window("My game");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Welcome! Press space to jump, or escape to exit.", true);
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
		if (key_pressed(KEY_SPACE)) screen_reader_output("Jump!", true);
		// Move enemies, update timers and so on.
	}
}
```

One iteration of the loop is also called a frame. The call to `wait()` does more than waiting. It receives the input that has arrived since the last call and updates what functions such as `key_pressed()` and `mouse_pressed()` return, calls the listeners of events such as `on_key_press`, updates gamepads and keeps the window responsive. As a result:

* Call `wait(5);` in every loop that runs for more than a moment, including the loops in menus and dialogs you write yourself. Without it, no input arrives, the operating system soon considers the program frozen, and the loop uses all of the processor time it can get.
* Call it once per iteration, and check all input after it.
* Don't use a long wait to pause the game, such as `wait(2000);`, if the player should be able to do something in the meantime. Check a timer in the loop instead.
* Closing the window with alt+F4 or its close button does not end a script that has a `main()` function. Your loop decides which keys exit the game.

A script can also be written without a loop, see `APP_CALLBACK_MODE`.

## Choosing an input function
* `key_pressed()` is true once for each press. Use it for jumping, shooting or choosing something.
* `key_down()` is true for as long as the key is held. Use it for walking, together with a timer that sets the speed.
* `key_repeating()` is true for the press and for each automatic repeat, as in a text editor. Use it to move through menus and lists.
* `key_released()` is true once when the key is let go. Use it for charged shots.
* `get_characters()` returns the text that was typed. Use it for names and chat messages.

The mouse functions `mouse_pressed()`, `mouse_down()` and `mouse_released()` work in the same way, and so do similar methods of the joystick class. By default, a key press is used up by the first call that reports it, see `legacy_input_mode`. Input can also call your functions by itself, see the Events topic.

## Window management notes:
* A game has one main window, which is created with `show_window()` and is the one that all global window functions work with. Additional windows can be created with the game_window class, but few games need them.
* Without an NVGT window, there is no way to capture keyboard and mouse input from the user. Dialogs such as `alert()` and `input_box()` work without one.
* When your window loses focus, all keys are considered released and no more input arrives until the user returns. Use `is_window_active()` if your game should be paused in the meantime.
* Windows, dialogs, input and the clipboard must only be used on the main thread, which is the one that runs your `main()` function. Do not call functions such as `alert`, `input_box` or `show_window` through the `async` class, a `thread` or a `thread_pool`. Some platforms, most notably MacOS, crash the program if you do. Do the background work on the other thread and show its result from the main thread, using `thread_is_main` if you need to check where your code is running.
