# Fresh Start

This page is for you if you want to make games with NVGT and have little or no experience with programming. It explains how to install NVGT, how to write and run your first scripts, and where to continue from there. If you have used BGT before, read Upgrading from BGT as well.

## What is NVGT?

NVGT, the Nonvisual Gaming Toolkit, is an engine for audio games, that is, games that can be played by ear. You write what should happen in your game as text, in a scripting language called AngelScript. NVGT reads this text and carries it out. It plays the sounds, speaks through the player's screen reader, tells your script which keys are pressed, and turns the finished game into a program that others can run without installing NVGT.

## Installing NVGT

### Windows

Download the installer from [nvgt.dev](https://nvgt.dev) and run it. Leave the component "File associations and context menus" selected, so that you can run and compile scripts from File Explorer. Other components add NVGT to the search path, so that you can type `nvgt` in a terminal, and install this documentation.

### Linux

Download the archive for Linux from [nvgt.dev](https://nvgt.dev) and extract it, for example to a directory called nvgt in your home directory. If the system refuses to start the program, make it executable with `chmod +x nvgt`. Add the directory to your `PATH` if you want to type `nvgt` anywhere.

### macOS

Download the version for macOS from [nvgt.dev](https://nvgt.dev) and copy the application to your Applications folder. If macOS blocks it the first time, allow it in the Privacy and Security section of the system settings. When the application is opened without a script, it shows a menu in which you can choose one to run or compile.

### Android

You can also run scripts on an Android phone or tablet. Download the .apk file from [nvgt.dev](https://nvgt.dev), allow the installation when Android asks, and open a script in the application. This is good for a small test. Files next to the script, such as your sounds and your own includes, usually can't be reached in this way, so for a real game compile an .apk file on a computer, as described in Making Games for Phones and Touch Screens.

There is no version of NVGT itself for iPhones and iPads. Games for them are compiled on a computer, see Releasing for macOS and iOS.

### Checking the installation

Open a terminal and type `nvgt --version`. On a Mac, use the NVGT application's menu instead.

## Choosing a Code Editor

Scripts are plain text files, so any plain text editor works, but not a word processor such as Word. These are common choices among blind programmers:

* Notepad++, for Windows, is small and starts quickly.
* Visual Studio Code, for Windows, Linux and macOS, has extensive support for screen readers. It can also complete the names of NVGT's functions and classes as you type, as explained below.
* Nano, for Linux and macOS, works in the terminal.

Set your screen reader to read punctuation while you program, because brackets and semicolons matter, and set your editor or screen reader to announce indentation if you find this helpful.

### Code Completion in Visual Studio Code

An extension called AngelScript Language Server (`sashi0034.angel-lsp`) completes names, shows the parameters of functions and jumps to definitions. It learns what NVGT offers from a file that NVGT generates:

1. Install the extension from the Extensions view of Visual Studio Code.
2. In a terminal, go to the folder that contains your scripts and type `nvgt -P`. This creates a file called as.predefined there. Do it again whenever you update NVGT.
3. The extension only handles files ending in .as by default. Open the settings as JSON, with the command "Preferences: Open User Settings (JSON)", and add these lines, changing the path to the include folder of your NVGT installation:

```json
"files.associations": {"*.nvgt": "angelscript"},
"angelScript.includePath": ["C:/nvgt/include"],
"angelScript.supportsForEach": true
```

4. Open the folder that contains your scripts, rather than only one script, so that the extension finds as.predefined.

The extension is not part of NVGT, and it can report problems in scripts that NVGT accepts. Other editors can use as.predefined too if they support this language server.

NVGT's repository contains another extension, in the folder extra/vscode. It runs and debugs scripts from the editor, and it has a simpler completion that needs no settings if NVGT is in your PATH. You can use it alone or together with the language server. Its README.md explains the installation, and Debugging Scripts explains the debugger.

## Your First NVGT Script

### Example 1: Hello World with an Alert

Create a file called hello.nvgt with the following content:

```NVGT
void main() {
	alert("Hello", "Hello, world! Welcome to NVGT!");
}
```

Now run it. On Windows, press enter on the file in File Explorer, or open its context menu and choose Run Script. On any system, you can type `nvgt hello.nvgt` in a terminal, in the directory of the file. A message box appears. When you close it, the script is finished.

Line by line, this means:

* `void main()` begins a function with the name main. A function is a group of instructions with a name. NVGT looks for the one called main and starts there. `void` means that it doesn't produce a result, and the parentheses are empty because it needs no information.
* The brace `{` marks the beginning of the function's content, and `}` on the last line the end.
* `alert(...)` calls a function that is built into NVGT and shows a message box. It wants two pieces of information, called arguments, which are separated by a comma: the title and the text. Text is written between quotation marks.
* The semicolon ends the instruction. Nearly every instruction needs one.

### If something goes wrong

Make a mistake on purpose: remove the semicolon and run the script again. NVGT shows a message with the name of the file, the line, the column in parentheses and a description, in this case that it expected a semicolon. The position is where NVGT noticed the problem, which can be a little after the real mistake. If there are several messages, correct the first one and try again, because the others are often a consequence of it.

### Example 2: Speaking with Screen Readers

A game doesn't show message boxes all the time; it has a window of its own, speaks, and reacts to keys.

```NVGT
void main() {
	show_window("My First Game");
	screen_reader_speak("Welcome! Press space to hear a message, or escape to exit.", true);
	while (true) {
		wait(5);
		if (key_pressed(KEY_SPACE)) screen_reader_speak("You pressed space.", true);
		if (key_pressed(KEY_ESCAPE)) return;
	}
}
```

* `show_window` opens the window of the game. Without a window, no keys are received.
* `screen_reader_speak` speaks through the screen reader. The second argument, `true`, means that it interrupts what is being said. If no screen reader is running, you hear nothing; the next example solves this.
* `while (true)` repeats the instructions between its braces again and again. Such a loop is the heart of every game: check the keys, move things, play sounds, and start over.
* `wait(5)` pauses for 5 milliseconds. Every loop of this kind needs a call to `wait`, or the window stops responding and the script uses a whole processor core for nothing.
* `if` carries out an instruction only if its condition is true, here if a key has just been pressed.
* `return` leaves the function. Because this is the main function, the script ends.

### Example 3: A Complete Interactive Example

```NVGT
#include "speech.nvgt"
int number = 0;
void main() {
	show_window("Counter");
	speak("Press up and down arrow to count, enter to hear the count, or escape to exit.");
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		if (key_pressed(KEY_UP)) {
			number++;
			speak(number);
		}
		if (key_pressed(KEY_DOWN)) {
			number--;
			speak(number);
		}
		if (key_pressed(KEY_RETURN)) speak("The count is " + number + ".");
	}
}
```

* `#include "speech.nvgt"` adds the content of another script, in this case one that comes with NVGT. It provides the function `speak`, which uses the screen reader if there is one and a speech synthesizer otherwise.
* `int number = 0;` creates a variable, a place with a name in which a value is kept. `int` means that it holds a whole number.
* `number++` adds one to the variable, `number--` subtracts one.
* `"The count is " + number + "."` joins texts and the value of the variable into one text.
* If more than one instruction depends on an `if`, they are put between braces.

Try to change this script: add a key that sets the count back to 0, or make the number stop at 10.

## Running vs. Compiling Scripts

While you work on a game you simply run the script. To give the game to others, compile it: NVGT then creates a program that works without NVGT, and by default packages it in a zip file together with the sounds and libraries that it needs.

On Windows, the context menu of a script contains a submenu, Compile Script, with an entry for each system and for release and debug builds. In a terminal, type `nvgt -c hello.nvgt`. Use a release build for your players. Compiling your project for distribution explains the details.

## Core Concepts at a Glance

### Scripts

A game can consist of any number of scripts, but only one is run or compiled, the main script, and only one `main` function may exist.

### Includes

```NVGT
#include "speech.nvgt" // Comes with NVGT.
#include "player.nvgt" // A script of your own, in the same directory as this one.
```

NVGT looks for an include first in the directory of the script that contains the line, then in its own include directory. Some of the includes that come with NVGT are:

* speech.nvgt: speaking with or without a screen reader.
* menu.nvgt: menus.
* audio_ui.nvgt: dialogs with text fields, lists and buttons.
* form.nvgt: the older version of such dialogs.
* sound_pool.nvgt: many sounds at positions in the game world.
* settings.nvgt: saving the player's preferences.

### Assets

Everything a game needs besides scripts, above all sounds, is called an asset. While developing, keep the sounds in a directory of your project and load them by their relative path, such as "sounds/step.ogg". Always write the path with a forward slash, which works on all systems, and use the same upper and lower case letters as in the file name. Later you can combine the sounds in a pack, a single file which can be encrypted.

## Where to Go from Here

* The Game Development Tutorial teaches programming from the beginning. Read it next.
* Exercises with Solutions contains tasks for each chapter of that tutorial, from very easy ones to small games.
* Game Programming in Practice develops complete games step by step.
* The engine tutorials each treat one subject, such as audio, menus or networking.
* The references describe every function and class. You don't have to read them from beginning to end, but look something up whenever you meet a name you don't know.
* The samples directory of the source code contains scripts to read and change. They are described in Official Samples Walkthrough.
* The website [nvgt.dev](https://nvgt.dev) has links to the community, where you can ask questions.
