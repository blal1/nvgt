# Debugging Scripts
NVGT contains a debugger for scripts. It can pause a script at any point, show the values of variables, execute the script one statement at a time and run additional code, all without changing the script itself. You can use it in a terminal, or from an editor such as Visual Studio Code.

## Starting the debugger
This section and the following ones describe the debugger in the terminal. For the other way see Debugging in an editor below.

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

## Debugging in an editor
NVGT supports the Debug Adapter Protocol, by which many editors control debuggers. You set breakpoints in the script itself, and the editor shows the call stack and the variables in its own views, which a screen reader can read like the rest of the editor.

### Visual Studio Code
The folder extra/vscode of NVGT's repository contains an extension that does the rest. Its README.md explains how to install it. Then:
1. Open your script and press F9 on a line to set a breakpoint.
2. Press F5 to start the script. If you are asked for a debugger, choose NVGT.
3. When the script pauses, F10 steps over, F11 steps into, shift+F11 steps out and F5 continues. Shift+F5 ends the script.
4. The Run and Debug view, which ctrl+shift+D opens, contains the variables, the call stack and the breakpoints. In the Debug Console, which ctrl+shift+Y opens, you can type an expression and read what the script prints.

### Other editors
Configure the editor to start this command as a debug adapter that communicates over stdin and stdout:

```
nvgt --dap
```

The editor sends a launch request with these values:
* program: the path of the script. It can also be given on the command line, after --dap.
* args: a list of arguments for the script. Optional.
* stopOnEntry: true to pause at the first statement of the script. Optional.

If the editor connects to a port instead, or if you want to start the game yourself, give a port:

```
nvgt --dap=4711 mygame.nvgt
```

NVGT waits until an editor connects to port 4711 and sends an attach request. If the editor disconnects without ending the script, it continues to run and the editor can connect again. With port 0 the system chooses a free one, which NVGT prints. Only programs on the same computer can connect, but any of them can, and it can then execute code. Don't leave such a script running without need.

As with -d, use nvgt.exe on Windows. A compiled game doesn't contain any of this and treats --dap as one of its own arguments.

### What is different in an editor
* Expressions don't need a type, and they can use local variables and the properties of the current object: `player.health * 2`, `items[0].name`. Variables can also be changed.
* A breakpoint can have a condition, such as `i == 5`, or a number of hits after which it pauses. It can also be a log point, which prints a message without pausing; expressions in braces are replaced by their values. If a condition can't be evaluated, the script pauses and the output says why.
* The script pauses when an exception occurs that it doesn't catch. The editor can turn this off, or also pause for exceptions that are caught.
* All threads pause together. A thread that is busy in a function of NVGT, such as wait, pauses when this function returns.
* While the script is paused, its window continues to react to the system, but not to the player.
* An expression in the Watch view or a condition that takes too long is aborted.
* What the script prints appears in the editor. With `nvgt --dap` without a port, the script can't read from the terminal, because the editor uses stdin.

## Notes
* While the debugger waits for a command, the script is completely stopped. A window that it has shown doesn't react during that time, and some screen readers become slow when the focus is in such a window. Switch to the terminal before you pause the script, or set breakpoints that are reached before the window is shown.
* Timers continue to run while the script is paused, so parts of a game that depend on time may behave differently.
* The debugger in the terminal hasn't been tested much with scripts that use several threads, and it has no commands for threads. An editor can show them.
* The errors and exceptions of a script are explained in the user manual. Often the call stack in such a message already shows what you need, without the debugger.
