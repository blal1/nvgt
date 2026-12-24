# user interface
This section contains all functions that involve directly interacting with the user, be that by showing a window, checking the state of a key, or placing data onto the users clipboard. These handle generic input such as from the keyboard, and also generic output such as an alert box.

## Window management notes:
* You can only have one NVGT window showing at a time.
* without an nvgt window, there is no way to capture keyboard and mouse input from the user.
* It is strongly advised to always put `wait(5);` in your main loops. This prevents your game from hogging the CPU, and also prevents weird bugs with the game window sometimes freezing etc.
* Windows, dialogs, input and the clipboard must only be used on the main thread, which is the one that runs your `main()` function. Do not call functions such as `alert`, `input_box` or `show_window` through the `async` class, a `thread` or a `thread_pool`. Some platforms, most notably MacOS, crash the program if you do. Do the background work on the other thread and show its result from the main thread, using `thread_is_main` if you need to check where your code is running.
