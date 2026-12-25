# Subscripting
This section contains the classes and functions for compiling and running AngelScript code while a game is running, which is known as subscripting.

Subscripting lets a game load code that isn't part of it, such as levels, items or quests written by the game's developers or players, scripts that server administrators can change without restarting the server, or a console for running code while debugging. The code is compiled into a script module of its own, separate from the game's code in the nvgt_game module, and the game then calls the functions in it.

* script_module holds the code. Get one with script_get_module(), add code to it, build it and initialize its global variables with reset_globals(), then find its functions and global variables.
* script_function is a function of a module, which can be called with a dictionary of arguments or retrieved into a funcdef handle and called like any other function.
* script_type is a class, interface or enum, and tells which properties and methods it has. Get the type of any value with script_get_type().
* script_object reads and writes the properties of an object and calls its methods by name. Together with script_type, it also helps in a game without modules, for example to save objects of any class.

The code in a module can only use the parts of NVGT allowed by its access mask, set with script_module::set_access_mask(), so that code from players can be kept away from files, the network and the operating system. script_module::set_permissions() controls this more precisely, down to single functions, and covers plugins, imported functions and shared code too.

The function script_reload() has nothing to do with other modules: it replaces the code of the game itself while you develop it. Functions of the game can be shared with a module by importing them, and classes with the shared keyword.

The Subscripting Tutorial in the manual explains these concepts in depth, with a complete example.
