# Debugging Scripts
NVGT contains a debugger for scripts. It can pause a script at any point, show the values of variables, execute the script one statement at a time and run additional code, all without changing the script itself.

## Starting the debugger
Use the command line version of NVGT with the option -d or --debug:

```
nvgt -d mygame.nvgt
```

On Windows this must be nvgt.exe; nvgtw.exe, which has no console, refuses the option. On other platforms there is only one version.

The debugger only works when a script is run from source. A compiled game doesn't contain it.

## The prompt
The script doesn't start immediately. Its global variables have been created, but main hasn't been called yet, so that you can set breakpoints first. Whenever the last line in the terminal is `[dbg]>`, the debugger is waiting for a command. Type a command and press enter. Type h for a list of all commands.

If you press enter without a command, the last action is repeated, which is one of continue, step into, step over and step out. At the beginning this is continue. After a single n you can therefore step through a function by just pressing enter.

On Windows, press ctrl+c while the script is running to pause it wherever it is. While the debugger is waiting for a command, ctrl+c ends NVGT.

Each time the script pauses, the file, the line number and the current function are shown.

## Commands
These commands continue the script:
* c: continue until the next breakpoint, or until you pause the script.
* s: step into. Execute one statement. If it calls a function of the script, pause at the beginning of that function.
* n: step over. Execute until the next statement of the current function. Functions that it calls run without a pause, unless they contain a breakpoint.
* o: step out. Continue until the current function has returned.
* a: abort the script.

These show something:
* w: where am I? Shows the call stack, which is the current function, the one that called it, and so on, with their files and line numbers.
* p followed by a name: print a variable, for example `p health`. It finds local variables, properties of the current object, `this`, and global variables, also those in a namespace, such as `p game::score`. It only accepts a name. For anything longer, such as `player.health` or `items[0]`, use e.
* l v: list the local variables with their values. A variable whose declaration hasn't been executed yet may show a meaningless value.
* l m: list the properties of the current object, in a class method.
* l g: list the global variables.
* l b: list the breakpoints with their numbers.
* l s: show statistics of the garbage collector.
* h: list the commands.

These change something:
* b followed by a file name, a colon and a line number: set a breakpoint, for example `b mygame.nvgt:31`.
* b followed by a function name: set a breakpoint at the beginning of a function, for example `b load_map`. If several functions have this name, it applies to the one that is called first.
* r followed by a number: remove the breakpoint with this number, as shown by l b.
* r all: remove all breakpoints.
* e followed by a type and an expression: evaluate it and print the result.

## Evaluating code
The command e first needs the type of the result, then the code:
* `e int health * 2` prints the result of a calculation with a global variable.
* `e string "Lives: " + lives` creates a string.
* `e bool load_map("cave.txt")` calls a function of the script.
* `e void lives = 9;` changes a global variable. The type void means that there is no result.

The code can use global variables and functions, but not the local variables of the function in which the script is paused. Print these with p or l v.

Without a semicolon, the code is a single expression whose value is returned. If it contains a semicolon, it is treated as complete statements, and you must write `return` yourself unless the type is void, for example `e int int a = 5; return a * a;`.

If the code calls a function that contains a breakpoint, the script pauses there too.

## Breakpoints
A breakpoint is a place in the script where it pauses, before the line is executed.

The file name is given without its directory, also for included files. If there is no code on the given line, the breakpoint moves to the next line that has some. A breakpoint for a function is turned into one for its first line when the function is called for the first time.

You can also set breakpoints from the script:
* `void debug_break()`: pauses the script immediately.
* `void debug_add_file_breakpoint(const string&in filename, int line)`: sets a breakpoint at a line.
* `void debug_add_func_breakpoint(const string&in function_name)`: sets a breakpoint at the beginning of a function. If several classes or namespaces have a function with this name, put the class or namespace in front, for example `debug_add_func_breakpoint("player::jump")`. The command b accepts such a name as well.

None of them does anything if the script isn't being debugged, so they can remain in the script while you work on it. debug_break is useful for problems that rarely occur, since you can put it inside an `if`, for example `if (health < 0) debug_break();`.

## An example session
Save this script as lives.nvgt:

```NVGT
#pragma console

int lives = 3;

int damage(int amount) {
	int result = amount * 2;
	return result;
}

void main() {
	int health = 10;
	health -= damage(3);
	println("Health: " + health);
	lives--;
	println("Lives: " + lives);
}
```

Start it with `nvgt -d lives.nvgt` and type these commands:
1. `b damage` sets a breakpoint at the function damage.
2. `c` starts the script. It pauses at line 6, in the function damage.
3. `l v` shows that amount is 3.
4. `n` executes the line, and `p result` now prints 6.
5. `w` shows that damage was called from line 12 of main.
6. `e void lives = 9;` changes the global variable.
7. `c` continues. The script prints "Health: 4" and "Lives: 8".

## Notes
* While the debugger waits for a command, the script is completely stopped. A window that it has shown doesn't react during that time, and some screen readers become slow when the focus is in such a window. Switch to the terminal before you pause the script, or set breakpoints that are reached before the window is shown.
* Timers continue to run while the script is paused, so parts of a game that depend on time may behave differently.
* The debugger hasn't been tested much with scripts that use several threads, and it has no commands for threads.
* The errors and exceptions of a script are explained in the user manual. Often the call stack in such a message already shows what you need, without the debugger.
