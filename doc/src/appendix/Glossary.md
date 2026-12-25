# Glossary

This page explains the words that you will meet in this documentation, in a few plain sentences each. The name at the end of an entry is the page that teaches the subject. The words are in alphabetical order.

### AngelScript
The programming language in which you write games for NVGT. It was made by Andreas Jönsson and is used by other programs too. Its syntax resembles C++ and C#. See AngelScript Language Reference.

### API
All the functions, classes and constants that NVGT offers to your scripts. The API references are the part of this documentation that describes them one by one.

### Argument
A value that you give to a function when you call it. In `wait(5)`, the argument is 5. The variable that receives it inside the function is called a parameter. See Game Development Tutorial.

### Array
A numbered list of values of the same type, such as `int[]` or `string[]`. The first element has the number 0. See Game Development Tutorial.

### Assertion
A line that states what must be true at this point, written with `assert`. If it isn't true, the program stops with an exception. See Debugging and Testing Your Game.

### Asset
A file that your game needs while it runs, such as a sound or a map. `#pragma asset` adds it to the compiled package. See Compiling your project for distribution.

### Atomic
An operation that other threads can never see half finished. NVGT has atomic variables for values that several threads change. See Concurrency Tutorial.

### Attenuation
How a sound becomes quieter with distance. See Audio and 3D Spatialization Tutorial.

### Audio engine
The object that mixes all sounds and sends the result to the sound card. NVGT creates one for you, `sound_default_engine`, and most games never need another. See Audio and 3D Spatialization Tutorial.

### Audio form
A dialog made of buttons, text fields, lists and other controls that is operated by ear and keyboard. The include audio_ui.nvgt provides it, and form.nvgt is its predecessor. See Audio Forms Tutorial and User Interface and Accessibility Tutorial.

### BGT
The Blastbay Gaming Toolkit, an older engine for audio games on Windows that is no longer developed. NVGT follows its example, and many scripts can be converted. See Upgrading From BGT.

### Block
The code between an opening and a closing brace. A variable that is declared in a block exists only until the end of it. See AngelScript Language Reference.

### Boolean
A value that is either true or false, with the type `bool`. Conditions are always boolean. See Game Development Tutorial.

### Breakpoint
A place in the script where the debugger stops, so that you can look at the variables. See Debugging Scripts.

### Bundle
The package with everything that a game needs, made when you compile: the program, its assets, its documents and its libraries. See Compiling your project for distribution.

### Bytecode
The form into which a script is translated before it is executed. A compiled game contains the bytecode, but not the text that you wrote. See Subscripting Tutorial.

### Callback
A function of yours that you hand over to somebody else, who calls it when the time has come. For example, the pathfinder asks a callback how difficult a square is to cross. See Pathfinder Tutorial.

### Call stack
The list of functions that are running at a given moment: the current one, the one that called it, and so on down to `main`. Error messages contain it, because it shows how the program came to a place. See Error Messages Explained.

### Cast
Treating a handle as one to another class, written `cast<enemy>(object)`. The result is null if the object isn't of that class. See AngelScript Language Reference.

### Class
The description of a kind of object: which values it has and what it can do. `player` could be a class with a health and a method called `jump`. See Game Development Tutorial.

### Client
In a network game, the program that a player uses to connect to the server. See Networking and Multiplayer Tutorial.

### Compile
To translate a script into a program that runs without NVGT. The word is also used for the check that NVGT makes each time it starts a script, which is why a script that you only run can have compilation errors. See Compiling your project for distribution.

### Constant
A name for a value that never changes, such as `KEY_SPACE`, or your own with the word `const`. See AngelScript Language Reference.

### Constructor
The function of a class that runs when an object is created. It has the same name as the class. The destructor, with a `~` before its name, runs when the object is destroyed. See AngelScript Language Reference.

### Coroutine
A function that takes turns with others. It runs until it calls `yield`, then another one continues. Unlike threads, only one is ever running at a time. See Concurrency Tutorial.

### Datastream
An object from which data is read or to which it is written, in order, whatever is behind it: a file, a piece of memory or a file in a pack. See Files and Streams in Depth.

### Debug build
A compiled game that still knows its files and line numbers, so that error messages are more precise. Players receive a release build instead. See Compiling your project for distribution.

### Debugger
A tool that stops a running script, shows its variables and executes it step by step. See Debugging Scripts.

### Decibel
The unit of volume in NVGT. 0 is the original volume of a sound, -6 is half of its amplitude, and -100 is silence. It is not a percentage. See Audio and 3D Spatialization Tutorial.

### Development version
A version of NVGT that has not been released yet. It has the newest functions, and possibly the newest mistakes. See Changelog.

### Dictionary
A collection in which each value has a name, called the key, rather than a number. It suits saved games well. See Serialization Tutorial.

### Engine
The part that does the general work of a game, such as playing sounds, reading the keyboard and running the script, so that you only write what is particular to yours. NVGT is an engine. In the audio pages, the word usually means the audio engine.

### Enum
A list of names for whole numbers that belong together, such as the four directions. See AngelScript Language Reference.

### Event
Something that happens at a certain moment, such as a key press or a message that arrives from the network. Your game asks for events or receives them through a callback.

### Exception
An error during the execution of a script, such as a division by zero. It ends the program unless a `try` and `catch` block deals with it. See Error Messages Explained.

### Exit code
A number that a program gives back to the system when it ends. 0 means that all went well. See Operator Precedence and CLI Reference.

### Float
A number with decimals. `float` takes 4 bytes and is accurate to about 7 digits, `double` takes 8 bytes and is accurate to about 15. See AngelScript Language Reference.

### Frame
One round of the main loop of a game. In audio, one sample for each channel. See Performance Optimization Guide.

### Funcdef
The description of a kind of function: its parameters and what it returns. A handle to a funcdef can refer to any function that fits, which is how callbacks are declared. See AngelScript Language Reference.

### Function
A group of instructions with a name, which you can execute by calling that name. See Game Development Tutorial.

### Garbage collector
The part that finds objects which refer to each other in a circle and that nobody else uses any more, and removes them from memory. All other objects are removed without it, as soon as they are no longer used. See Memory Management Information.

### Global variable
A variable declared outside of all functions and classes. Every function can use it, and it exists until the program ends. See Game Development Tutorial.

### Handle
A variable that refers to an object instead of containing one, written with an `@`, as in `sound@ s`. Several handles can refer to the same object, and a handle can also refer to nothing, which is called null. See AngelScript Language Reference.

### Hash
A short value computed from data, which changes completely if the data changes a little. It tells you whether a file is the right one. See Pack Files and Security Tutorial.

### HRTF
Head-related transfer function: a filter that changes a sound as your head and ears would if it came from a certain direction. With headphones, it lets the player hear whether something is in front, behind or above. See Audio and 3D Spatialization Tutorial.

### Include
A script that is inserted into another with a line such as `#include "speech.nvgt"`. NVGT comes with many, and you can write your own. See Fresh Start.

### Instance
Another word for an object: the class is the description, and each instance is one thing made from it. A running copy of your program is also called an instance.

### Interface
A list of methods that a class promises to have. Code that works with the interface accepts all classes that keep the promise. See AngelScript Language Reference.

### Library
Ready-made code in a file of its own, such as a .dll file on Windows. Plugins are libraries. See Compiling your project for distribution.

### Listener
The point from which the player hears the world. In a game with positioned sounds, you move it along with the player. See Audio and 3D Spatialization Tutorial.

### Main
The function called `main`, with which a script begins.

### Main loop
The loop that runs as long as the game does. Each round reads the keys, moves what moves and then calls `wait`. See Game Development Tutorial.

### Method
A function that belongs to a class and works with one object of it, as in `s.play()`. See Game Development Tutorial.

### Mixer
An object through which several sounds pass, so that they can be made quieter, faded or changed by an effect together. A game typically has one for music and one for effects. See Audio and 3D Spatialization Tutorial.

### Mutex
A lock that only one thread can hold at a time. It protects data that several threads use. See Concurrency Tutorial.

### Namespace
A name in front of other names, which prevents two things with the same name from getting in each other's way, as in `spec::path`. See AngelScript Language Reference.

### Null
The value of a handle that refers to nothing. Using it as if there were an object causes a null pointer access. See Error Messages Explained.

### Object
A thing made from a class, with its own values. Two sounds are two objects of the class `sound`. See Game Development Tutorial.

### Pack
One file that contains many others, usually the sounds of a game. It can be encrypted, and it can be embedded in the program. See Pack Files and Security Tutorial.

### Pan
The position of a sound between left and right. See Audio and 3D Spatialization Tutorial.

### Parameter
See Argument.

### Pathfinder
An object that finds a way from one place on a map to another around obstacles. See Pathfinder Tutorial.

### Peer
The other side of a network connection, known by a number. For a server, each connected player is a peer. See Networking and Multiplayer Tutorial.

### Pitch
How high or low a sound is. In NVGT it is a percentage that also changes the speed: 200 is one octave higher and twice as fast. See Audio and 3D Spatialization Tutorial.

### Plugin
An addition to NVGT that brings more functions, such as databases. A script loads it with `#pragma plugin`. See Plugin Creation, if you want to write one.

### Port
In a network, a number that says which program on a computer a message is for. To port a game means something else: to make it run on another system or engine. See Networking and Multiplayer Tutorial.

### Pragma
A line that begins with `#pragma` and gives an instruction to NVGT itself, not to your game: which files to add, which plugin to load, and so on. See Toolkit Configuration.

### Profiler
A tool that measures in which functions a script spends its time. See Performance Optimization Guide.

### Property
A value that belongs to an object, as in `s.volume`. Some properties are really a pair of functions, so that changing them has an effect at once. See AngelScript Language Reference.

### Random seed
The number from which a random generator starts. The same seed always gives the same series of numbers, which is useful for tests. See Debugging and Testing Your Game.

### Reference
A parameter marked with `&`, which gives a function access to the variable of the caller, or saves copying it. See AngelScript Language Reference.

### Release build
The compiled game for your players. It is smaller than a debug build, and its error messages contain no line numbers. See Compiling your project for distribution.

### Return value
The result that a function gives back to its caller. A function of the type `void` has none. See Game Development Tutorial.

### Sample
One measurement of a sound wave. CD quality has 44100 for each second and channel, which is the sample rate. People also call a short recorded sound a sample. See Audio and 3D Spatialization Tutorial.

### Screen reader
A program that reads what is on the screen aloud or in braille, such as NVDA, JAWS, Narrator, VoiceOver, TalkBack or Orca. See User Interface and Accessibility Tutorial.

### Script
A text file with the code of your game, or a part of it. Its name ends in .nvgt. See Fresh Start.

### Serialization
Turning values in memory into text or bytes that can be saved or sent, and back again. See Serialization Tutorial.

### Server
In a network game, the program to which all players connect and which decides what happens. See Networking and Multiplayer Tutorial.

### Sound pool
A class that manages many sounds at once, and updates them as the player moves. It comes from the include sound_pool.nvgt. See Positional Audio with the Sound Pool.

### Streaming
Reading a long sound little by little while it plays, rather than loading it completely first. See Audio and 3D Spatialization Tutorial.

### String
A piece of text, written between quotes. See Game Development Tutorial.

### Stub
A ready-made program for one system, to which NVGT attaches your script when it compiles. See Compiling your project for distribution.

### Subscripting
Compiling and running other scripts from within your script, for example extensions written by players. See Subscripting Tutorial.

### Synthesizer
A program that makes a voice or a sound from nothing instead of playing a recording.

### Terminal
A window in which you type commands and read their text output, such as Command Prompt or PowerShell on Windows. It is also called the console or the command line. See Operator Precedence and CLI Reference.

### Thread
A part of a program that runs at the same time as the others. See Concurrency Tutorial.

### Timer
A stopwatch in your script. Its property `elapsed` tells how much time has passed since it was started. See Time and Timers in Games.

### TTS
Text to speech: a synthetic voice that speaks text. In NVGT it usually means the class `tts_voice`, as opposed to the screen reader of the player. See User Interface and Accessibility Tutorial.

### Type
What kind of value a variable holds, such as `int`, `string` or `sound`. See Game Development Tutorial.

### Variable
A named place for a value that can change. See Game Development Tutorial.

### Vector
Three numbers, x, y and z, which together describe a position, a direction or a speed. See Audio and 3D Spatialization Tutorial.
