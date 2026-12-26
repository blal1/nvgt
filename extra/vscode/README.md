# NVGT for Visual Studio Code
Write, check, run, debug and compile scripts of the [NonVisual Gaming Toolkit](https://nvgt.dev), a game engine for audio games. Many of its users are blind, so everything here can be done with the keyboard, and results are given as text that a screen reader reads.

* Run and debug scripts, with breakpoints, the call stack and the values of variables. The debugger itself is a part of NVGT.
* Check a script for errors without starting it, and compile it into a program for other computers and phones.
* Names are completed and the parameters of functions are shown, each with a short description. This covers what NVGT contains, your script and the files it includes.
* Go to a definition, and list the symbols of a file.
* Syntax highlighting, comments, brackets and a few snippets.

## Setup
1. Install NVGT with the option `--dap`, which `nvgt --help` lists.
2. If NVGT is not in the PATH or in the usual folder of its installer, open the settings, search for `nvgt.path` and enter the full path of nvgt.exe, or of nvgt on other systems.
3. Open the folder that contains your scripts with "File: Open Folder". Visual Studio Code asks whether you trust it, see below.
4. Open a file ending in .nvgt and press F5.

With a single file instead of a folder most things work too, but an exception in a script is then only shown in the terminal and not in the Problems view.

## Commands
Press F1 and type NVGT to find these commands. The extension sets no keys, so that none collides with those of your screen reader. You can choose your own under "Preferences: Open Keyboard Shortcuts".

* NVGT: Run Script. What the script prints is in the terminal.
* NVGT: Debug Script. F5 does the same if there is no launch.json.
* NVGT: Check Script for Errors. The script is compiled but not started. Plugins it uses are loaded.
* NVGT: Compile Script to a Program. You choose the system that the program is for.
* NVGT: Show Output of NVGT. It contains the messages of the last checks and compilations.
* NVGT: Update the List of Functions and Classes. This happens by itself when NVGT has changed.

All of them save changed scripts first.

## With a screen reader
* After running, checking or compiling, one notification contains the number of errors and the first one, such as "2 errors. main.nvgt, line 4: Expected ';'". Its buttons go to that line or to the Problems view. A script that ends without an error is not announced.
* F8 and shift+F8 go through all errors. Ctrl+shift+M, or command+shift+M, opens the Problems view.
* To read a notification that has gone, use the command "Notifications: Show Notifications".
* Alt+F2, option+F2 or on Linux shift+alt+F2 opens the accessible view, in which you can read a hover, a notification or the terminal line by line. "Show or Focus Hover" is control+K control+I.
* When the debugger pauses, Visual Studio Code reads out the place. The Run and Debug view contains the variables and the call stack.
* Set `nvgt.completion` to false if you find the suggestions disturbing.

How this was meant to sound, and what has been tried with which screen reader, is in [ACCESSIBILITY.md](ACCESSIBILITY.md). Please report what doesn't work.

## Trusted folders
A script can do anything on your computer. In a folder that you don't trust, the extension never starts NVGT, and it ignores the settings `nvgt.path` and `nvgt.arguments` of the folder. Reading scripts with highlighting and completion still works.

In a remote window (SSH, WSL, containers) the extension and NVGT run on the other computer, so its sound is heard there. In folders that exist only in the browser or on a server, only highlighting and snippets are available.

## Settings
* `nvgt.path`: the command line version of NVGT.
* `nvgt.arguments`: options for NVGT itself, such as `--warnings=1`.
* `nvgt.completion`: turn this off if you don't want completion, parameters, hovers and definitions from this extension.

## The list of functions and classes
NVGT writes the list of what it contains into the storage folder of the extension. If the folder of the script or the workspace contains a file called as.predefined, that one is used instead. Create it with `nvgt -Pas.predefined mygame.nvgt` if your script uses plugins, because the list then includes them, and do so again after updating NVGT.

## Configurations in launch.json
A configuration with the request `launch` starts a script. It can contain:
* `program`: the path of the script.
* `args`: a list of arguments for the script, which it finds in ARGS from index 1 on.
* `stopOnEntry`: true to pause at the first statement.
* `nvgtArguments`: options for NVGT that replace those of `nvgt.arguments`.

A configuration with the request `attach` connects to a script that was started with a port, for example `nvgt --dap=4711 mygame.nvgt`. It needs `port`.

```json
{
	"version": "0.2.0",
	"configurations": [
		{"type": "nvgt", "request": "launch", "name": "Debug my game", "program": "${workspaceFolder}/mygame.nvgt"},
		{"type": "nvgt", "request": "attach", "name": "Connect to my game", "port": 4711}
	]
}
```

In tasks.json, the problem matchers `$nvgt` and `$nvgt-exception` find compilation errors and exceptions.

## Together with a language server
This extension doesn't check scripts while you type, rename symbols or find references. AngelScript Language Server (`sashi0034.angel-lsp`) does more and also reads as.predefined. If you associate *.nvgt with the language `angelscript`, as NVGT's manual describes, that extension provides completion, and this one is silent except for its commands. Nothing is then announced twice.
