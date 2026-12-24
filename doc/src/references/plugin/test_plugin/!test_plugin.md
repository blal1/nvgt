# test_plugin
The test_plugin plugin does nothing useful for games. It's the smallest example of a plugin written in C++, and NVGT's developers use it to check that plugins can be loaded. See Plugin Creation for an explanation of its source code, which is in plugin/test_plugin.

`#pragma plugin test_plugin`

Releases of NVGT don't contain it. To get it, build NVGT on Windows with the CMake option `-DNVGT_TEST_PLUGIN=ON`. It can't be built for other platforms.

## Functions
* `void do_test();`: shows a message box that says that the plugin works, and returns when the user closes it.
* `void do_exception();`: throws an exception, to show how a plugin reports an error to the script.
* `bool test_plugin_got_sound(sound@+ snd);`: returns true if the handle isn't null. This shows that a plugin can use the types of NVGT in its functions.

When the program ends, the plugin prints a line to the console, which shows that it was told about it.

There is no loop to call and nothing to clean up. `do_test()` waits for the user, so only the thread that calls it stops.

## Example
```NVGT
#pragma plugin test_plugin

void main() {
	do_test();
	try {
		do_exception();
	} catch {
		alert("The plugin threw an exception", get_exception_info());
	}
	sound s;
	alert("Did the plugin receive the sound?", test_plugin_got_sound(s) ? "Yes" : "No");
}
```
