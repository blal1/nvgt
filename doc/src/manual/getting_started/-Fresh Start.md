# Fresh Start
This is the starting point for anyone who is interested in game development and who has found this engine, but who does not have much experience with programming concepts or the history of older game engines that are similar to this one.

If you are completely new to programming or audio game development, welcome! This guide will walk you through everything you need to get started with NVGT, from installing the toolkit to running your very first script. By the end of this guide, you will have a solid foundation to explore the rest of the NVGT manual and begin creating your own audio games.

## What is NVGT?
The Nonvisual Gaming Toolkit (NVGT) is a game engine designed primarily for creating audio games - games that can be played without sight. NVGT uses a scripting language based on AngelScript, which is similar to C++ but much easier to learn. With NVGT, you can create everything from simple text adventures to complex multiplayer games, all with accessible audio feedback.

NVGT is the spiritual successor to the Blastbay Game Toolkit (BGT), so if you have experience with BGT, you will find many familiar concepts here - though NVGT includes many improvements and modern features.

## Installing NVGT
Getting NVGT set up on your computer is straightforward, regardless of which operating system you use.

### Windows
1. Download the latest NVGT release from [nvgt.dev](https://nvgt.dev) or the GitHub releases page.
2. Extract the downloaded archive to a location of your choice, such as `C:\nvgt`.
3. NVGT scripts (files ending in `.nvgt`) will automatically be associated with the NVGT runner once you run your first script.

### Linux
1. Download the Linux release from [nvgt.dev](https://nvgt.dev).
2. Extract the archive to a directory such as `~/nvgt`.
3. You may need to make the nvgt binary executable: `chmod +x nvgt`
4. Consider adding the NVGT directory to your PATH for convenience.

### macOS
1. Download the macOS release from [nvgt.dev](https://nvgt.dev).
2. Extract the archive to a location such as `/Applications/nvgt` or your home directory.
3. You may need to allow the application in System Preferences > Security & Privacy if macOS blocks it.
4. Run nvgt from the terminal or set up file associations.

## Choosing a Code Editor
To write NVGT scripts, you will need a text editor. Here are some accessible options:

* **Notepad++** (Windows): A popular, lightweight editor with good screen reader support. This is the recommended choice for Windows users.
* **Visual Studio Code** (Windows, Linux, macOS): A powerful editor with excellent accessibility features and extensions. Works well with NVDA, JAWS, and VoiceOver.
* **Nano or Vim** (Linux, macOS): Terminal-based editors that work well with screen readers for those comfortable with command-line interfaces.

Whatever editor you choose, make sure it can save files with the `.nvgt` extension as plain text.

## Your First NVGT Script
Let us create a simple script to verify that NVGT is working correctly on your system.

### Example 1: Hello World with an Alert
Open your text editor and type the following code:

```NVGT
void main() {
	alert("Hello", "Hello, world! Welcome to NVGT!");
}
```

Save this file as `hello.nvgt` and then run it by either:
* Double-clicking the file in your file explorer (Windows), or
* Running `nvgt hello.nvgt` from the command line.

You should see (or hear, with a screen reader) a dialog box with the message "Hello, world! Welcome to NVGT!"

Let us break down what this code does:
* `void main()` - This is the entry point of your script. Every NVGT script needs a main function; it is where execution begins.
* `{ }` - These curly braces define a code block containing the statements that make up the function.
* `alert("Hello", "Hello, world! Welcome to NVGT!");` - This calls the built-in `alert` function, which displays a message box. The first argument is the title, the second is the message content.

### Example 2: Speaking with Screen Readers
NVGT can speak directly to screen readers or use SAPI voices. Try this:

```NVGT
void main() {
	screen_reader_speak("Welcome to NVGT! Press enter to exit.", true);
	wait_for_key_press();
}

void wait_for_key_press() {
	show_window("My First Game");
	while (true) {
		wait(5);
		if (key_pressed(KEY_RETURN) or key_pressed(KEY_ESCAPE)) return;
	}
}
```

Save this as `speak.nvgt` and run it. You will hear your screen reader (or SAPI voice if no screen reader is active) speak the message.

Key concepts introduced here:
* `screen_reader_speak(message, interrupt)` - Speaks text using the user's screen reader. The second parameter `true` means it will interrupt any currently speaking text.
* `show_window(title)` - Creates a window that can receive keyboard input. This is required for key detection to work.
* `wait(milliseconds)` - Pauses execution for the specified number of milliseconds. `wait(5)` pauses for 5 milliseconds.
* `key_pressed(key)` - Returns true if the specified key was just pressed. Use constants like `KEY_RETURN`, `KEY_ESCAPE`, `KEY_SPACE`, etc.
* `while (true)` - Creates a loop that runs continuously until we explicitly exit it with `return`.

### Example 3: A Complete Interactive Example
Here is a slightly more interactive example that combines several concepts:

```NVGT
#include "speech.nvgt"

int number = 0;

void main() {
	show_window("Counter Game");
	speak("Welcome to the counter! Press up arrow to increase, down arrow to decrease, enter to hear the current count, or escape to exit.");
	
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			speak("Goodbye!");
			return;
		}
		if (key_pressed(KEY_UP)) {
			number += 1;
			speak("" + number);
		}
		if (key_pressed(KEY_DOWN)) {
			number -= 1;
			speak("" + number);
		}
		if (key_pressed(KEY_RETURN)) {
			speak("The current count is " + number);
		}
	}
}
```

This example introduces:
* `#include "speech.nvgt"` - This includes the speech library, giving you access to the convenient `speak()` function.
* Variables - `int number = 0;` creates an integer variable and sets it to zero.
* String concatenation - `"" + number` converts the number to a string for speaking.

## Running vs. Compiling Scripts
When developing, you can simply run your `.nvgt` files directly. However, when you want to share your game with others, you will want to compile it into an executable.

### Running a Script
* **Windows**: Double-click the `.nvgt` file, or right-click and select "Run script".
* **Command line**: Run `nvgt yourscript.nvgt`

### Compiling a Script
To create a standalone executable that others can run without having NVGT installed:

* **Windows**: Right-click the `.nvgt` file and select "Compile script (release)".
* **Command line**: Run `nvgt -c yourscript.nvgt`

This creates an executable file (`.exe` on Windows) that contains your compiled code, protected and ready for distribution.

For debug builds with additional error information, use `nvgt -C yourscript.nvgt` or select "Compile script (debug)" from the context menu.

## Core Concepts at a Glance

### Scripts
An NVGT script is a text file with the `.nvgt` extension containing your game code. The main file of your game needs a `void main()` function as its entry point.

### Includes
As your projects grow, you will want to split code into multiple files. Use the `#include` directive to load other scripts:

```NVGT
#include "speech.nvgt"      // Load a built-in include from NVGT's include folder
#include "myhelpers.nvgt"   // Load a file from your project directory
```

NVGT comes with many useful includes such as:
* `speech.nvgt` - Easy text-to-speech functions
* `sound_pool.nvgt` - Manage positioned sounds in your game world
* `form.nvgt` - Create accessible dialogs and forms

### Assets
Most games need sound files, music, and other resources. Keep these in your project folder and load them using relative paths. For distribution, you can pack assets into encrypted archives using NVGT's pack system.

## Where to Go from Here
Now that you have NVGT running and understand the basics, here are your next steps:

1. **Game Development Tutorial** (`-Game Development Tutorial.md`): A comprehensive, hands-on tutorial that teaches programming concepts through building real projects. Start here if you want structured learning.

2. **Memory Management Information** (`Memory Management Information.md`): Learn about handles, references, and garbage collection. Important for writing efficient code.

3. **API References**: The references section contains detailed documentation for every class, function, and feature in NVGT. Use this as a reference when you need to know exactly how something works.

4. **Example Games**: Look at the example games included with NVGT to see how complete projects are structured.

5. **Community**: Join the NVGT Discord server for help, discussion, and to share your creations with other developers.

The journey of game development is exciting and rewarding. Do not be discouraged if things seem confusing at first - programming is a skill that improves with practice. Start with simple projects, experiment freely, and most importantly, have fun creating!
