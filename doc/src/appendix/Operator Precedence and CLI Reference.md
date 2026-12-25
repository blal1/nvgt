# Operator Precedence and CLI Reference

This appendix lists the order in which the operators of the scripting language are evaluated, then describes every command line option of NVGT.

## Operator Precedence

When an expression contains several operators, those that come first in this list are evaluated first. Operators on the same level are evaluated from left to right, except where noted.

### Operators that take one value

These bind tighter than all operators that take two values.

1. Scope resolution `::`.
2. What follows a value: indexing `[]`, calls `()`, member access `.`, and the postfix `++` and `--`.
3. What precedes a value: `not` or `!`, `-`, `+`, `~`, the prefix `++` and `--`, and `@` to refer to a handle.

### Operators that take two values

1. `**`: power.
2. `*`, `/`, `%`: multiplication, division, remainder.
3. `+`, `-`: addition and joining of strings, subtraction.
4. `<<`, `>>`, `>>>`: left shift, logical right shift, arithmetic right shift.
5. `&`: bitwise and.
6. `^`: bitwise exclusive or.
7. `|`: bitwise or.
8. `<=`, `<`, `>=`, `>`: comparison.
9. `==`, `!=`, `is`, `!is`, `xor` or `^^`: equality, identity of handles, logical exclusive or.
10. `and` or `&&`: logical and.
11. `or` or `||`: logical or.
12. `?:`: conditional expression.
13. `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `**=`, `&=`, `|=`, `^=`, `<<=`, `>>=`, `>>>=`: assignment, evaluated from right to left, so that `a = b = 5` sets both variables.

### Notes on Operators

The words `and`, `or`, `not` and `xor` mean exactly the same as `&&`, `||`, `!` and `^^`. Do not confuse them with `&`, `|`, `~` and `^`, which work on the individual bits of integers.

`and` and `or` stop as soon as the result is known. In `@enemy != null and enemy.health > 0`, the health is not looked at if there is no enemy.

Several rules differ from what you may know from other languages:

* The bitwise operators are evaluated before comparisons. `flags & 4 != 0` means `(flags & 4) != 0`, unlike in C.
* `**` is evaluated from left to right, so `2 ** 3 ** 2` is 64, and a minus sign in front of the first number belongs to that number: `-2.0 ** 2.0` is 4.
* `>>` fills the vacated bits with zeros even if the number is negative: `-8 >> 1` is 2147483644. Use `>>>` to keep the sign.
* Dividing two integers gives an integer without the fraction: `7 / 2` is 3. Make one of them a floating point number, as in `7 / 2.0`, to get 3.5.
* `+` joins from left to right, so `1 + 2 + " lives"` is "3 lives" and `"Lives: " + 1 + 2` is "Lives: 12". Use parentheses around a calculation inside a message.

When you have to think about the order, add parentheses.

### Example

```NVGT
#pragma console
void main() {
	println("2 + 3 * 4 = " + (2 + 3 * 4)); // 14: multiplication first.
	println("(2 + 3) * 4 = " + ((2 + 3) * 4)); // 20.
	println("2 ** 3 * 4 = " + (2 ** 3 * 4)); // 32: power first.
	println("true or false and false = " + (true or false and false)); // true: and first.
	println("(true or false) and false = " + ((true or false) and false)); // false.
	println("6 & 3 == 2 = " + (6 & 3 == 2)); // true: bitwise and first.
	println("7 / 2 = " + (7 / 2)); // 3: both are integers.
	println("Score: " + 1 + 2); // 12: two strings are added one after the other.
	println("Score: " + (1 + 2)); // 3.
}
```

## NVGT Command Line Interface

The same program runs scripts, debugs them and compiles them.

### Basic Usage

```
nvgt [options] script.nvgt [-- arg1 arg2 ...]
```

On Windows there are two programs: nvgt.exe is a console application, and nvgtw.exe is the same thing without a console. nvgtw shows errors in a window. Use nvgt in a terminal, in build scripts, and for the `-d` and `--dap` options, which nvgtw refuses.

Options can be written in a short form with one dash or a long form with two. The value of a short option may follow it directly or after a space (`-w1` or `-w 1`); that of a long option follows an equals sign (`--warnings=1`). The exception is `-P`, whose value is optional and must be attached.

### Options for running and compiling

* `-c`, `--compile`: compile the script in release mode.
* `-C`, `--compile-debug`: compile the script in debug mode.
* `-p platform`, `--platform=platform`: the platform to compile for: auto (the default, meaning the current one), windows, windows_arm64, linux, linux_arm64, mac, android or ios.
* `-d`, `--debug`: run the script in the debugger. See Debugging Scripts.
* `--dap`, `--dap=port`: let an editor debug the script, over stdin and stdout or over a port of this computer. See Debugging Scripts.
* `-w level`, `--warnings=level`: what to do with compiler warnings. 0 ignores them, which is the default, 1 prints them, 2 treats them as errors.
* `-i script`, `--include=script`: include another script, as `#include` does. Repeatable.
* `-I directory`, `--include-directory=directory`: also search this directory for included scripts. Repeatable.
* `--callbacks`: run the script in callback mode, with `app_init`, `app_iterate`, `app_event` and `app_quit`.
* `--legacy`: run the script in the ordinary mode, with `main`. Without either option NVGT uses `main` if the script has one, otherwise callback mode if it has `app_iterate`.

### Options for bundling and configuration

* `-a path`, `--asset=path`: bundle a file or directory with the compiled program, as `#pragma asset` does. Repeatable.
* `-A path`, `--asset-document=path`: bundle a document, as `#pragma document` does. Repeatable.
* `-s name=value`, `--set=name=value`: set a configuration property. Repeatable.
* `-S path`, `--settings=path`: load configuration properties from a file. Repeatable.

### Other options

* `-q`, `--quiet`: do not show anything when a compilation succeeds.
* `-Q`, `--silent`: do not show anything about compilation, not even errors, nor the message about an exception that was not caught. The exit code tells whether it worked.
* `-P`, `-Ppath`, `--generate-predefined`, `--generate-predefined=path`: write an as.predefined file, which editors such as VS Code can use for code completion. With a script, as in `nvgt -P mygame.nvgt`, it includes the plugins that the script loads.
* `-V`, `--version`: print version information and exit.
* `-h`, `--help`: list the options and exit.

### Running Scripts

```
nvgt mygame.nvgt
```

Everything after the script's name is passed to the script. If an argument for the script begins with a dash, put two dashes before the first one, or NVGT takes it for an option of its own:

```
nvgt mygame.nvgt -- --level 5 --difficulty hard
```

### Accessing Arguments in Scripts

`ARGS` is an array of strings. Its first element, `ARGS[0]`, is the path of the script when running from source and an empty string in a compiled program, so the arguments themselves start at index 1 in both cases. `COMMAND_LINE` is a single string with the arguments separated by spaces and without the script's path. It can't tell where an argument that contains spaces begins and ends, so prefer `ARGS`.

```NVGT
#pragma console
void main() {
	println("Everything: " + COMMAND_LINE);
	for (uint i = 1; i < ARGS.length(); i++) println("Argument " + i + ": " + ARGS[i]);
}
```

### Compiling Scripts

```
nvgt -c mygame.nvgt
nvgt -C mygame.nvgt
nvgt -c -p linux mygame.nvgt
```

The first command makes a release build, the second a debug build, and the third a Linux build from any system. Compiling for a platform requires its stub, a file named nvgt_ followed by the platform's name and .bin in the stub directory of the NVGT installation. See Compiling your Project for Distribution.

### Words for Conditional Compilation

Lines between `#if word` and `#endif` are only compiled if the word is defined, and those between `#if_not word` and `#endif` only if it isn't. You can define your own words with `#define word`. NVGT defines these:

* `windows`, `linux`, `mac`, `android` or `ios`: the platform that you compile for, or the one you are using if you just run the script.
* `arm64`: the platform is windows_arm64 or linux_arm64. The words `windows` or `linux` are then defined too, and so is the full name.
* `desktop` or `mobile`: `mobile` means Android and iOS, `desktop` everything else.
* `include`: the file is being included by another script. A file can use `#if_not include` around a `main` function that tests it, which is then ignored by the scripts that include it.
* `plugin_` followed by a name, such as `plugin_nvgt_curl`: a `#pragma plugin` line earlier in the script has loaded this plugin.

```NVGT
#pragma console
void main() {
	#if desktop
	println("Use the arrow keys to move.");
	#endif
	#if mobile
	println("Swipe to move.");
	#endif
}
```

### Bundling Assets

```
nvgt -c -a sounds.dat -a music -A readme.txt mygame.nvgt
```

Assets are copied into the bundle next to the executable, or inside the application for mac, Android and iOS. They are not merged into the executable itself; that is what `#pragma embed` does with pack files. To give a file another name in the bundle, write both separated by a semicolon and quote the whole argument: `-a "build/sounds.dat;sounds.dat"`.

### Warnings

```
nvgt -w 1 mygame.nvgt
nvgt -c -w 2 mygame.nvgt
```

Warnings are ignored unless you ask for them, and they often point at real mistakes, such as a number that loses its sign, so it is a good habit to look at them from time to time.

### Configuration Files

Any configuration property can be given with `-s`, for example `-s build.windows_bundle=0`, or kept in a file. NVGT looks for the following:

* config.ini, config.properties and config.json in the directory of the NVGT executable, for all projects on this computer.
* Files with the name of the NVGT executable and the same extensions, for example nvgt.ini or nvgtw.ini, in its directory or a directory above it.
* A file with the name of the script and the extension .properties, .ini or .json, for example mygame.ini beside mygame.nvgt.
* The nearest file named .nvgtrc, in INI format, in the directory of the script or a directory above it. This is handy when a project has several scripts.
* Files given with `-S`.

`#pragma config` lines in the script are applied last and win over all of these. The properties, and which file wins if several set the same one, are described in Toolkit Configuration.

### UI Launcher

If you start nvgtw on Windows, or the application on a Mac, without telling it what to run, it shows a small menu with which you can run a script, compile one in release or debug mode, read the version and the command line options, visit nvgt.dev, or exit.

### Errors and Exit Codes

Errors and warnings are written to the standard error stream (stderr), so they don't mix with what a script prints. nvgtw shows them in a window instead.

* 0: success.
* 64: no script was given.
* 65: the script contains errors and could not be run, or its as.predefined file could not be made.
* 70: the script could not be compiled into an executable, stopped because of an unhandled exception, or returned a negative number.
* 73: the as.predefined file could not be written.
* 78: there is a mistake in the options or configuration, for example an unknown option or a script file that doesn't exist.

If the script runs to its end, the exit code is what `int main()` returned, or what was passed to `exit()`, or 0 if `main` returns nothing. A compiled program also ends with 70 when an exception isn't handled, and with 65 if its code could not be loaded, for example because it was compiled with a stub from another version of NVGT.

In a build script:

```
nvgt -c -q mygame.nvgt || echo The build failed
```

## Debug vs Release Builds

A script that is run from source or compiled with `-C` is in debug mode. A script can find out whether it runs as a compiled program with `SCRIPT_COMPILED`, but not in which of the two modes it was compiled.

A debug build keeps the names of functions and variables, the file names and the line numbers, so the message shown when an exception isn't caught says where it happened. This is useful for a tester's copy, but it also shows the players some of the structure of your script, and the additional information makes the bytecode larger.

A release build (`-c`) leaves this information out, and leaves out the check that normally happens at each statement. An exception that isn't caught is still reported with the name of the function, but the file and line are no longer known.

Before you give your game to others, test the release build itself, from its own folder or, better, on another computer. Most problems that only appear there are not caused by the compiler but by a missing file, for example a sound that is on your computer but was not listed as an asset.
